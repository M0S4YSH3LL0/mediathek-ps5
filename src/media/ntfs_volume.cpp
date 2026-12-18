// Mediathek - Reading NTFS volumes the console does not mount: partitions, folders, files.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ported from EVO Player's reader (src/evo_ntfs.c, github.com/sainsaji/EVO-PLAYER-PS5, by
// sainsaji, GPL-3.0-or-later). What differs: every size and offset taken from the disk is
// checked against the volume and capped (the console's heap is fixed and a failed allocation
// ends the app), a file's size comes from its own record rather than the folder's index, names
// are matched with the volume's own upper-case table, and reads are cached in one buffer so a
// folder of films costs a few disk reads, not one per film.

#include "media/ntfs_volume.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>

namespace hui::media
{

namespace
{

constexpr std::uint32_t kStandardInformation = 0x10;
constexpr std::uint32_t kAttributeList = 0x20;
constexpr std::uint32_t kVolumeName = 0x60;
constexpr std::uint32_t kData = 0x80;
constexpr std::uint32_t kIndexRoot = 0x90;
constexpr std::uint32_t kIndexAllocation = 0xA0;
constexpr std::uint32_t kEnd = 0xFFFFFFFFu;

constexpr std::uint16_t kCompressedFlag = 0x0001;
constexpr std::uint16_t kEncryptedFlag = 0x4000;
constexpr std::uint32_t kDirectoryFlag = 0x10000000u;
constexpr std::uint64_t kReferenceMask = 0x0000FFFFFFFFFFFFull;
constexpr std::uint64_t kVolumeRecord = 3;
constexpr std::uint64_t kUpcaseRecord = 10;
constexpr std::uint32_t kSector = 512;
constexpr std::uint32_t kMaxRecordSize = 4096;
constexpr std::uint32_t kMaxIndexBlock = 65536;
constexpr std::size_t kUpcaseEntries = 65536;
// A folder's records are read in one go of this much: the records of one folder's files were
// mostly written together, so one read through the helper serves dozens of them.
constexpr std::uint32_t kRecordReadAhead = 64u << 10;
// 100-nanosecond steps from 1601 to 1970.
constexpr std::uint64_t kNtEpochSeconds = 11644473600ull;
constexpr char16_t kI30[] = u"$I30";

std::uint16_t u16(const std::uint8_t *p)
{
    return static_cast<std::uint16_t>(p[0] | p[1] << 8);
}
std::uint32_t u32(const std::uint8_t *p)
{
    return static_cast<std::uint32_t>(p[0]) | static_cast<std::uint32_t>(p[1]) << 8 |
           static_cast<std::uint32_t>(p[2]) << 16 | static_cast<std::uint32_t>(p[3]) << 24;
}
std::uint64_t u64(const std::uint8_t *p)
{
    return static_cast<std::uint64_t>(u32(p)) | static_cast<std::uint64_t>(u32(p + 4)) << 32;
}

bool power_of_two(std::uint64_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

std::int64_t unix_time(std::uint64_t nt)
{
    const std::uint64_t seconds = nt / 10000000ull;
    return seconds > kNtEpochSeconds ? static_cast<std::int64_t>(seconds - kNtEpochSeconds) : 0;
}

void append_utf8(std::string *out, std::uint32_t c)
{
    if (c < 0x80)
    {
        out->push_back(static_cast<char>(c));
    }
    else if (c < 0x800)
    {
        out->push_back(static_cast<char>(0xC0 | c >> 6));
        out->push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
    else if (c < 0x10000)
    {
        out->push_back(static_cast<char>(0xE0 | c >> 12));
        out->push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out->push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
    else
    {
        out->push_back(static_cast<char>(0xF0 | c >> 18));
        out->push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
        out->push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
        out->push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
}

std::string utf8_of(const std::u16string &units)
{
    std::string out;
    for (std::size_t i = 0; i < units.size(); ++i)
    {
        std::uint32_t c = units[i];
        if (c >= 0xD800 && c <= 0xDBFF && i + 1 < units.size() && units[i + 1] >= 0xDC00 &&
            units[i + 1] <= 0xDFFF)
        {
            c = 0x10000 + ((c - 0xD800) << 10) + (units[i + 1] - 0xDC00u);
            ++i;
        }
        append_utf8(&out, c);
    }
    return out;
}

// False for bytes that are not UTF-8.
bool utf16_of(std::string_view text, std::u16string *out)
{
    out->clear();
    std::size_t i = 0;
    while (i < text.size())
    {
        const auto byte = [&](std::size_t at) { return static_cast<unsigned char>(text[at]); };
        const unsigned char lead = byte(i);
        std::uint32_t c = 0;
        std::size_t more = 0;
        if (lead < 0x80)
            c = lead;
        else if ((lead & 0xE0) == 0xC0)
            c = lead & 0x1Fu, more = 1;
        else if ((lead & 0xF0) == 0xE0)
            c = lead & 0x0Fu, more = 2;
        else if ((lead & 0xF8) == 0xF0)
            c = lead & 0x07u, more = 3;
        else
            return false;
        if (more > 0 && i + more >= text.size())
            return false;
        for (std::size_t k = 1; k <= more; ++k)
        {
            if ((byte(i + k) & 0xC0) != 0x80)
                return false;
            c = c << 6 | (byte(i + k) & 0x3Fu);
        }
        i += more + 1;
        if (c >= 0x10000)
        {
            c -= 0x10000;
            out->push_back(static_cast<char16_t>(0xD800 + (c >> 10)));
            out->push_back(static_cast<char16_t>(0xDC00 + (c & 0x3FF)));
        }
        else
        {
            out->push_back(static_cast<char16_t>(c));
        }
    }
    return true;
}

// Reads a disk in aligned blocks through one buffer, and keeps what it read last: the records of
// a folder's files lie together, and so do the pieces of a film read in order.
class Reader
{
  public:
    explicit Reader(BlockDevice *disk) : disk_(disk)
    {
    }

    // `size` bytes at byte `at` of the disk, any alignment; at least `fetch` bytes are asked for
    // when the disk must be read. Past the end of the disk reads zeros.
    bool read(std::uint64_t at, std::uint8_t *out, std::size_t size,
              std::uint32_t fetch = kBlockAlign)
    {
        if (buffer_.empty())
            buffer_.resize(kMaxBlockRead);
        while (size > 0)
        {
            if (at >= cached_at_ && at < cached_at_ + cached_size_)
            {
                const std::size_t take =
                    std::min<std::uint64_t>(size, cached_at_ + cached_size_ - at);
                std::memcpy(out, buffer_.data() + (at - cached_at_), take);
                out += take;
                at += take;
                size -= take;
                continue;
            }
            const std::uint64_t start = at & ~static_cast<std::uint64_t>(kBlockAlign - 1);
            const std::uint64_t wanted = std::max<std::uint64_t>(at - start + size, fetch);
            const auto ask = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                (wanted + kBlockAlign - 1) & ~std::uint64_t{kBlockAlign - 1}, kMaxBlockRead));
            const int got = disk_->read(start, buffer_.data(), ask);
            if (got < 0 || static_cast<std::uint32_t>(got) > ask)
            {
                cached_size_ = 0;
                return false;
            }
            std::memset(buffer_.data() + got, 0, ask - static_cast<std::uint32_t>(got));
            cached_at_ = start;
            cached_size_ = ask;
        }
        return true;
    }

  private:
    BlockDevice *disk_;
    std::vector<std::uint8_t> buffer_;
    std::uint64_t cached_at_ = 0;
    std::uint64_t cached_size_ = 0;
};

struct Geometry
{
    std::uint32_t cluster = 0;
    std::uint32_t record_size = 0;
    std::uint64_t mft_cluster = 0;
    std::uint64_t clusters = 0;
};

// The NTFS boot sector at byte `base` of the disk.
bool read_boot(BlockDevice &disk, std::uint64_t base, Geometry *out)
{
    std::uint8_t block[kBlockAlign];
    const std::uint64_t start = base & ~static_cast<std::uint64_t>(kBlockAlign - 1);
    if (base - start + kSector > kBlockAlign)
        return false;
    const int got = disk.read(start, block, kBlockAlign);
    if (got < static_cast<int>(base - start + kSector))
        return false;
    const std::uint8_t *b = block + (base - start);
    if (std::memcmp(b + 3, "NTFS    ", 8) != 0 || b[510] != 0x55 || b[511] != 0xAA)
        return false;
    const std::uint32_t sector = u16(b + 0x0B);
    const std::uint8_t per_cluster = b[0x0D];
    const std::uint32_t sectors = per_cluster > 0x80 ? 1u << (256 - per_cluster) : per_cluster;
    const std::uint64_t cluster = static_cast<std::uint64_t>(sector) * sectors;
    if (!power_of_two(sector) || sector < 256 || sector > 4096 || !power_of_two(cluster) ||
        cluster > (2u << 20))
        return false;
    const auto per_record = static_cast<std::int8_t>(b[0x40]);
    const std::uint64_t record =
        per_record < 0 ? 1ull << -per_record : static_cast<std::uint64_t>(per_record) * cluster;
    if (!power_of_two(record) || record < kSector || record > kMaxRecordSize)
        return false;
    out->cluster = static_cast<std::uint32_t>(cluster);
    out->record_size = static_cast<std::uint32_t>(record);
    out->mft_cluster = u64(b + 0x30);
    out->clusters = u64(b + 0x28) * sector / cluster;
    return out->clusters > 0 && out->mft_cluster < out->clusters;
}

// Update-sequence fixups: the last two bytes of every sector were swapped for a sequence
// number when the record was written; a sector that does not carry it was torn.
bool fix_up(std::uint8_t *b, std::uint32_t size)
{
    const std::uint16_t at = u16(b + 4);
    const std::uint16_t count = u16(b + 6);
    if (count < 2 || static_cast<std::uint32_t>(at) + 2u * count > size)
        return false;
    const std::uint32_t stride = size / (count - 1u);
    if (stride < 256 || stride * (count - 1u) != size)
        return false;
    const std::uint16_t sequence = u16(b + at);
    for (std::uint32_t i = 1; i < count; ++i)
    {
        std::uint8_t *end = b + i * stride - 2;
        if (u16(end) != sequence)
            return false;
        std::memcpy(end, b + at + 2 * i, 2);
    }
    return true;
}

// The next attribute of a record after `a` (the first when null), or null at the end.
const std::uint8_t *next_attribute(const std::uint8_t *record, std::uint32_t size,
                                   const std::uint8_t *a)
{
    const std::size_t at =
        a == nullptr ? u16(record + 0x14) : static_cast<std::size_t>(a - record) + u32(a + 4);
    if (at + 16 > size)
        return nullptr;
    const std::uint8_t *next = record + at;
    const std::uint32_t type = u32(next);
    const std::uint32_t length = u32(next + 4);
    if (type == kEnd || length < 16 || at + length > size || (length & 7) != 0)
        return nullptr;
    return next;
}

bool name_is(const std::uint8_t *name, std::size_t units, std::u16string_view want)
{
    if (units != want.size())
        return false;
    for (std::size_t i = 0; i < units; ++i)
        if (u16(name + 2 * i) != want[i])
            return false;
    return true;
}

// An attribute's name (in a record) is `want`, empty for none.
bool attribute_named(const std::uint8_t *a, std::u16string_view want)
{
    const std::size_t units = a[9];
    const std::size_t at = u16(a + 10);
    if (at + 2 * units > u32(a + 4))
        return false;
    return name_is(a + at, units, want);
}

struct Run
{
    std::uint64_t vcn = 0;
    std::uint64_t length = 0;
    std::int64_t lcn = -1; // -1: sparse, reads as zeros
};

struct Attribute
{
    bool found = false;
    bool resident = false;
    bool too_many_runs = false;
    std::uint16_t flags = 0;
    std::vector<std::uint8_t> value; // when resident
    std::vector<Run> runs;           // when not, in VCN order
    std::uint64_t size = 0;
    std::uint64_t initialized = 0;
};

} // namespace

struct NtfsVolume::Impl
{
    explicit Impl(BlockDevice *disk, std::uint64_t at) : reader(disk), base(at)
    {
    }

    Reader reader;
    std::uint64_t base;
    Geometry geometry;
    std::vector<Run> mft;
    std::string label;
    std::vector<std::uint16_t> upcase;
    bool upcase_tried = false;

    bool read(std::uint64_t at, std::uint8_t *out, std::size_t size,
              std::uint32_t fetch = kBlockAlign)
    {
        return reader.read(base + at, out, size, fetch);
    }

    // `size` bytes at byte `at` of what the runs map. `hint` keeps the run last used, so a file
    // read in order finds its place at once.
    bool read_runs(const std::vector<Run> &runs, std::uint64_t at, std::uint8_t *out,
                   std::size_t size, std::size_t *hint, std::uint32_t fetch = kBlockAlign)
    {
        const std::uint32_t cluster = geometry.cluster;
        std::size_t h = hint != nullptr ? *hint : 0;
        while (size > 0)
        {
            const std::uint64_t vcn = at / cluster;
            if (h >= runs.size() || vcn < runs[h].vcn || vcn - runs[h].vcn >= runs[h].length)
            {
                const auto it =
                    std::upper_bound(runs.begin(), runs.end(), vcn,
                                     [](std::uint64_t v, const Run &run) { return v < run.vcn; });
                if (it == runs.begin())
                    return false;
                h = static_cast<std::size_t>(it - runs.begin()) - 1;
                if (vcn - runs[h].vcn >= runs[h].length)
                    return false;
            }
            const Run &run = runs[h];
            const std::uint64_t inside = (vcn - run.vcn) * cluster + at % cluster;
            const std::uint64_t left = run.length * cluster - inside;
            const std::size_t take = static_cast<std::size_t>(std::min<std::uint64_t>(size, left));
            if (run.lcn < 0)
                std::memset(out, 0, take);
            else if (!read(static_cast<std::uint64_t>(run.lcn) * cluster + inside, out, take,
                           fetch))
                return false;
            out += take;
            at += take;
            size -= take;
        }
        if (hint != nullptr)
            *hint = h;
        return true;
    }

    // A non-resident attribute's runs, appended to `out`. A run outside the volume makes the
    // attribute damaged.
    bool decode_runs(const std::uint8_t *a, std::uint32_t length, Attribute *out) const
    {
        std::uint64_t vcn = u64(a + 0x10);
        const std::uint16_t at = u16(a + 0x20);
        if (at >= length)
            return false;
        const std::uint8_t *p = a + at;
        const std::uint8_t *end = a + length;
        std::int64_t lcn = 0;
        while (p < end && *p != 0)
        {
            const int length_bytes = *p & 0x0F;
            const int offset_bytes = *p >> 4;
            ++p;
            if (length_bytes == 0 || length_bytes > 8 || offset_bytes > 8 ||
                p + length_bytes + offset_bytes > end)
                return false;
            std::uint64_t count = 0;
            for (int i = 0; i < length_bytes; ++i)
                count |= static_cast<std::uint64_t>(p[i]) << (8 * i);
            p += length_bytes;
            if (count == 0 || count > geometry.clusters)
                return false;
            Run run;
            run.vcn = vcn;
            run.length = count;
            if (offset_bytes > 0)
            {
                std::uint64_t delta = 0;
                for (int i = 0; i < offset_bytes; ++i)
                    delta |= static_cast<std::uint64_t>(p[i]) << (8 * i);
                if (offset_bytes < 8 && (p[offset_bytes - 1] & 0x80) != 0)
                    delta |= ~0ull << (8 * offset_bytes); // a step backwards
                lcn = static_cast<std::int64_t>(static_cast<std::uint64_t>(lcn) + delta);
                if (lcn < 0 || static_cast<std::uint64_t>(lcn) >= geometry.clusters ||
                    count > geometry.clusters - static_cast<std::uint64_t>(lcn))
                    return false;
                run.lcn = lcn;
            }
            p += offset_bytes;
            if (out->runs.size() >= kMaxNtfsRuns)
            {
                out->too_many_runs = true;
                return false;
            }
            out->runs.push_back(run);
            vcn += count;
        }
        return true;
    }

    bool merge(const std::uint8_t *a, Attribute *out) const
    {
        const std::uint32_t length = u32(a + 4);
        out->found = true;
        if (a[8] == 0) // resident
        {
            const std::uint32_t size = u32(a + 0x10);
            const std::uint16_t at = u16(a + 0x14);
            if (static_cast<std::uint64_t>(at) + size > length)
                return false;
            out->value.assign(a + at, a + at + size);
            out->resident = true;
            out->size = out->initialized = size;
            return true;
        }
        if (length < 0x40)
            return false;
        if (u64(a + 0x10) == 0) // the first piece carries the sizes
        {
            out->flags = u16(a + 0x0C);
            out->size = u64(a + 0x30);
            out->initialized = std::min(u64(a + 0x38), out->size);
        }
        return decode_runs(a, length, out);
    }

    bool read_record(std::uint64_t number, std::vector<std::uint8_t> *out)
    {
        const std::uint32_t size = geometry.record_size;
        out->resize(size);
        if (number > std::numeric_limits<std::uint64_t>::max() / size ||
            !read_runs(mft, number * size, out->data(), size, nullptr, kRecordReadAhead))
            return false;
        if (std::memcmp(out->data(), "FILE", 4) != 0 || !fix_up(out->data(), size))
            return false;
        return (u16(out->data() + 0x16) & 1) != 0; // in use
    }

    // The attribute of a record with this type and name, all its pieces, following an attribute
    // list into extension records. True when it was read (or is not there: `found` says which).
    bool load(std::uint64_t record, std::uint32_t type, std::u16string_view name, Attribute *out)
    {
        *out = Attribute{};
        std::vector<std::uint8_t> base;
        if (!read_record(record, &base))
            return false;
        const std::uint32_t size = geometry.record_size;
        const std::uint8_t *list = nullptr;
        for (const std::uint8_t *a = next_attribute(base.data(), size, nullptr); a != nullptr;
             a = next_attribute(base.data(), size, a))
            if (u32(a) == kAttributeList)
                list = a;
        if (list == nullptr)
        {
            for (const std::uint8_t *a = next_attribute(base.data(), size, nullptr); a != nullptr;
                 a = next_attribute(base.data(), size, a))
                if (u32(a) == type && attribute_named(a, name) && !merge(a, out))
                    return false;
            return true;
        }

        // The list itself: in the record, or (long) in runs of its own.
        Attribute list_attribute;
        if (!merge(list, &list_attribute))
            return false;
        std::vector<std::uint8_t> entries = std::move(list_attribute.value);
        if (!list_attribute.resident)
        {
            if (list_attribute.size == 0 || list_attribute.size > kMaxNtfsAttributeList)
                return false;
            entries.resize(static_cast<std::size_t>(list_attribute.size));
            if (!read_runs(list_attribute.runs, 0, entries.data(), entries.size(), nullptr))
                return false;
        }
        std::vector<std::uint8_t> extension;
        std::uint64_t cached = ~0ull;
        for (std::size_t at = 0; at + 0x1A <= entries.size();)
        {
            const std::uint8_t *e = entries.data() + at;
            const std::uint16_t length = u16(e + 4);
            if (length < 0x1A || at + length > entries.size())
                break;
            at += length;
            const std::size_t units = e[6];
            const std::size_t name_at = e[7];
            if (u32(e) != type || name_at + 2 * units > length ||
                !name_is(e + name_at, units, name))
                continue;
            const std::uint64_t holder = u64(e + 0x10) & kReferenceMask;
            const std::uint64_t first_vcn = u64(e + 8);
            const std::uint8_t *source = base.data();
            if (holder != record)
            {
                if (holder != cached)
                {
                    if (!read_record(holder, &extension))
                        return false;
                    cached = holder;
                }
                source = extension.data();
            }
            for (const std::uint8_t *a = next_attribute(source, size, nullptr); a != nullptr;
                 a = next_attribute(source, size, a))
            {
                if (u32(a) != type || !attribute_named(a, name))
                    continue;
                if (a[8] != 0 && u64(a + 0x10) != first_vcn)
                    continue;
                if (!merge(a, out))
                    return false;
                break;
            }
        }
        std::stable_sort(out->runs.begin(), out->runs.end(),
                         [](const Run &a, const Run &b) { return a.vcn < b.vcn; });
        return true;
    }

    std::uint16_t fold(std::uint16_t c)
    {
        if (!upcase_tried)
        {
            upcase_tried = true;
            Attribute table;
            if (load(kUpcaseRecord, kData, u"", &table) && table.found && !table.resident &&
                table.size >= kUpcaseEntries * 2)
            {
                std::vector<std::uint8_t> bytes(kUpcaseEntries * 2);
                if (read_runs(table.runs, 0, bytes.data(), bytes.size(), nullptr))
                {
                    upcase.resize(kUpcaseEntries);
                    for (std::size_t i = 0; i < kUpcaseEntries; ++i)
                        upcase[i] = u16(bytes.data() + 2 * i);
                }
            }
        }
        if (!upcase.empty())
            return upcase[c];
        return c >= 'a' && c <= 'z' ? static_cast<std::uint16_t>(c - 32) : c;
    }

    // Every name in a folder's index, in index order: `emit(file name key, its length, record)`.
    // False when the index is damaged.
    template <typename Emit> bool walk_folder(std::uint64_t folder, Emit &&emit)
    {
        Attribute root;
        if (!load(folder, kIndexRoot, kI30, &root) || !root.found || !root.resident ||
            root.value.size() < 0x20)
            return false;
        Attribute allocation;
        if (!load(folder, kIndexAllocation, kI30, &allocation))
            return false;
        const std::uint32_t block = u32(root.value.data() + 8);
        if (block < kSector || block > kMaxIndexBlock || !power_of_two(block))
            return false;
        const std::uint32_t unit = block >= geometry.cluster ? geometry.cluster : kSector;
        // A damaged index can point back at itself: never read more blocks than it has.
        std::uint64_t blocks_left = allocation.found ? allocation.size / block + 1 : 0;
        std::size_t names = 0;

        // One index node, in order: the entries below a key before the key itself.
        const auto node = [&](auto &self, const std::uint8_t *p, const std::uint8_t *end,
                              int depth) -> bool
        {
            if (depth > kMaxNtfsDepth)
                return false;
            while (p + 16 <= end)
            {
                const std::uint16_t length = u16(p + 8);
                const std::uint16_t key = u16(p + 10);
                const std::uint16_t flags = u16(p + 12);
                if (length < 16 || p + length > end)
                    return false;
                if ((flags & 1) != 0) // a node below: its VCN is the entry's last 8 bytes
                {
                    if (!allocation.found || allocation.resident || length < 24 || blocks_left == 0)
                        return false;
                    --blocks_left;
                    const std::uint64_t vcn = u64(p + length - 8);
                    if (vcn > allocation.size / unit)
                        return false;
                    std::vector<std::uint8_t> below(block);
                    if (!read_runs(allocation.runs, vcn * unit, below.data(), block, nullptr) ||
                        std::memcmp(below.data(), "INDX", 4) != 0 || !fix_up(below.data(), block))
                        return false;
                    const std::uint8_t *header = below.data() + 0x18;
                    const std::uint32_t first = u32(header);
                    const std::uint32_t used = u32(header + 4);
                    if (0x18u + used > block || first >= used ||
                        !self(self, header + first, header + used, depth + 1))
                        return false;
                }
                if ((flags & 2) != 0) // the last entry has no key
                    break;
                if (16u + key <= length && key >= 0x42)
                {
                    if (++names > kMaxNtfsEntries)
                        return false;
                    emit(p + 16, key, u64(p) & kReferenceMask);
                }
                p += length;
            }
            return true;
        };
        const std::uint8_t *header = root.value.data() + 0x10;
        const std::uint32_t first = u32(header);
        const std::uint32_t used = u32(header + 4);
        if (0x10u + used > root.value.size() || first >= used)
            return false;
        return node(node, header + first, header + used, 0);
    }

    // A file name key's name, or false when it is one to leave out: a DOS-only name, ".", or
    // a "$" file of the root.
    static bool key_name(const std::uint8_t *key, std::uint16_t length, bool root,
                         std::u16string *out)
    {
        const std::size_t units = key[0x40];
        const std::uint8_t space = key[0x41];
        if (space == 2 || units == 0 || 0x42u + 2 * units > length)
            return false;
        out->resize(units);
        for (std::size_t i = 0; i < units; ++i)
            (*out)[i] = static_cast<char16_t>(u16(key + 0x42 + 2 * i));
        if (*out == u".")
            return false;
        return !(root && (*out)[0] == u'$');
    }

    // A file's size from its data and its time from its standard information.
    bool details(NtfsEntry *entry)
    {
        Attribute info;
        if (!load(entry->record, kStandardInformation, u"", &info) || !info.found ||
            !info.resident || info.value.size() < 0x10)
            return false;
        entry->mtime = unix_time(u64(info.value.data() + 0x08));
        if (entry->folder)
            return true;
        Attribute data;
        if (!load(entry->record, kData, u"", &data))
        {
            // Still listed, so the scan can say why it was left out.
            entry->refusal =
                data.too_many_runs ? NtfsRefusal::too_fragmented : NtfsRefusal::damaged;
            return data.too_many_runs;
        }
        entry->size = data.found ? data.size : 0;
        if (!data.found)
            entry->refusal = NtfsRefusal::damaged;
        else if ((data.flags & kEncryptedFlag) != 0)
            entry->refusal = NtfsRefusal::encrypted;
        else if ((data.flags & kCompressedFlag) != 0)
            entry->refusal = NtfsRefusal::compressed;
        return true;
    }
};

NtfsVolume::NtfsVolume() = default;
NtfsVolume::~NtfsVolume() = default;

bool NtfsVolume::mount(BlockDevice *disk, std::uint64_t offset)
{
    impl_ = std::make_unique<Impl>(disk, offset);
    Impl &v = *impl_;
    if (!read_boot(*disk, offset, &v.geometry))
    {
        impl_.reset();
        return false;
    }
    // The MFT's own map: its first record lies at the MFT's start, and its $DATA maps the rest.
    const std::uint32_t size = v.geometry.record_size;
    std::vector<std::uint8_t> first(size);
    bool has_list = false;
    Attribute map;
    bool ok = v.read(v.geometry.mft_cluster * v.geometry.cluster, first.data(), size) &&
              std::memcmp(first.data(), "FILE", 4) == 0 && fix_up(first.data(), size);
    for (const std::uint8_t *a = ok ? next_attribute(first.data(), size, nullptr) : nullptr;
         a != nullptr; a = next_attribute(first.data(), size, a))
    {
        if (u32(a) == kAttributeList)
            has_list = true;
        if (u32(a) == kData && attribute_named(a, u"") && a[8] != 0 &&
            !v.decode_runs(a, u32(a + 4), &map))
            ok = false;
    }
    ok = ok && !map.runs.empty();
    if (ok)
    {
        v.mft = std::move(map.runs);
        if (has_list) // a fragmented MFT: the rest of its map is in extension records
        {
            Attribute whole;
            if (v.load(0, kData, u"", &whole) && whole.found && !whole.runs.empty())
                v.mft = std::move(whole.runs);
        }
    }
    // The root must list, or this is no volume that can be read.
    std::vector<NtfsEntry> root;
    if (!ok || !list(kRootRecord, &root, false))
    {
        impl_.reset();
        return false;
    }
    Attribute name;
    if (v.load(kVolumeRecord, kVolumeName, u"", &name) && name.found && name.resident)
    {
        std::u16string units(name.value.size() / 2, u'\0');
        for (std::size_t i = 0; i < units.size(); ++i)
            units[i] = static_cast<char16_t>(u16(name.value.data() + 2 * i));
        v.label = utf8_of(units);
    }
    return true;
}

const std::string &NtfsVolume::label() const
{
    static const std::string none;
    return impl_ ? impl_->label : none;
}

bool NtfsVolume::list(std::uint64_t folder, std::vector<NtfsEntry> *out, bool details)
{
    out->clear();
    if (!impl_)
        return false;
    Impl &v = *impl_;
    const bool root = folder == kRootRecord;
    std::u16string name;
    const bool ok =
        v.walk_folder(folder,
                      [&](const std::uint8_t *key, std::uint16_t length, std::uint64_t record)
                      {
                          if (!Impl::key_name(key, length, root, &name))
                              return;
                          NtfsEntry entry;
                          entry.name = utf8_of(name);
                          entry.folder = (u32(key + 0x38) & kDirectoryFlag) != 0;
                          entry.size = entry.folder ? 0 : u64(key + 0x30);
                          entry.mtime = unix_time(u64(key + 0x10));
                          entry.record = record;
                          out->push_back(std::move(entry));
                      });
    if (!ok)
    {
        out->clear();
        return false;
    }
    if (details)
    {
        // A file whose record cannot be read is left out; the rest of the folder still lists.
        std::erase_if(*out, [&](NtfsEntry &entry) { return !v.details(&entry); });
    }
    return true;
}

bool NtfsVolume::find(std::string_view path, NtfsEntry *out, std::string *spelled)
{
    if (!impl_)
        return false;
    Impl &v = *impl_;
    NtfsEntry here;
    here.folder = true;
    here.record = kRootRecord;
    int depth = 0;
    std::u16string want;
    std::u16string name;
    std::string as_on_disk;
    while (!path.empty())
    {
        while (!path.empty() && path.front() == '/')
            path.remove_prefix(1);
        if (path.empty())
            break;
        const std::size_t slash = std::min(path.find('/'), path.size());
        const std::string_view part = path.substr(0, slash);
        path.remove_prefix(slash);
        if (!here.folder || ++depth > kMaxNtfsDepth || !utf16_of(part, &want))
            return false;
        // The exact name wins; else the first that NTFS would take for it, ignoring case.
        bool exact = false;
        bool folded = false;
        NtfsEntry match;
        const bool root = here.record == kRootRecord;
        const bool ok =
            v.walk_folder(here.record,
                          [&](const std::uint8_t *key, std::uint16_t length, std::uint64_t record)
                          {
                              if (exact || !Impl::key_name(key, length, root, &name) ||
                                  name.size() != want.size())
                                  return;
                              const bool same = name == want;
                              bool alike = true;
                              for (std::size_t i = 0; !same && alike && i < name.size(); ++i)
                                  alike = v.fold(name[i]) == v.fold(want[i]);
                              if (!alike || (folded && !same))
                                  return;
                              exact = same;
                              folded = true;
                              match.name = utf8_of(name);
                              match.folder = (u32(key + 0x38) & kDirectoryFlag) != 0;
                              match.size = match.folder ? 0 : u64(key + 0x30);
                              match.mtime = unix_time(u64(key + 0x10));
                              match.record = record;
                          });
        if (!ok || !folded)
            return false;
        here = std::move(match);
        as_on_disk += "/";
        as_on_disk += here.name;
    }
    if (here.record != kRootRecord && !v.details(&here))
        return false;
    *out = std::move(here);
    if (spelled != nullptr)
        *spelled = as_on_disk.empty() ? std::string("/") : as_on_disk;
    return true;
}

NtfsRefusal NtfsVolume::refusal(std::uint64_t record)
{
    if (!impl_)
        return NtfsRefusal::damaged;
    Attribute data;
    if (!impl_->load(record, kData, u"", &data))
        return data.too_many_runs ? NtfsRefusal::too_fragmented : NtfsRefusal::damaged;
    if (!data.found)
        return NtfsRefusal::damaged;
    if ((data.flags & kEncryptedFlag) != 0)
        return NtfsRefusal::encrypted;
    if ((data.flags & kCompressedFlag) != 0)
        return NtfsRefusal::compressed;
    return NtfsRefusal::none;
}

std::vector<NtfsSpot> find_ntfs_volumes(BlockDevice &disk)
{
    std::vector<NtfsSpot> spots;
    Geometry geometry;
    if (read_boot(disk, 0, &geometry))
    {
        spots.push_back(NtfsSpot{"", 0});
        return spots;
    }
    std::uint8_t first[kBlockAlign];
    if (disk.read(0, first, kBlockAlign) < static_cast<int>(kSector) || first[510] != 0x55 ||
        first[511] != 0xAA)
        return spots;
    const auto add = [&](std::size_t index, std::uint64_t lba)
    {
        // A drive with 4 KiB sectors counts its LBAs in those.
        for (const std::uint64_t sector : {std::uint64_t{kSector}, std::uint64_t{kBlockAlign}})
            if (lba <= std::numeric_limits<std::uint64_t>::max() / sector &&
                read_boot(disk, lba * sector, &geometry))
            {
                spots.push_back(NtfsSpot{"p" + std::to_string(index + 1), lba * sector});
                return;
            }
    };
    bool gpt = false;
    for (std::size_t i = 0; i < 4; ++i)
    {
        const std::uint8_t *entry = first + 0x1BE + 16 * i;
        const std::uint8_t type = entry[4];
        if (type == 0xEE)
            gpt = true;
        // Empty, extended and GPT entries hold no volume of their own.
        if (type == 0 || type == 0x05 || type == 0x0F || type == 0x85 || type == 0xEE)
            continue;
        add(i, u32(entry + 8));
    }
    if (!gpt)
        return spots;
    std::uint8_t header[kBlockAlign];
    for (const std::uint32_t sector : {kSector, kBlockAlign})
    {
        const std::uint64_t start = sector & ~static_cast<std::uint64_t>(kBlockAlign - 1);
        if (disk.read(start, header, kBlockAlign) < static_cast<int>(kSector))
            continue;
        const std::uint8_t *h = header + (sector - start);
        if (std::memcmp(h, "EFI PART", 8) != 0)
            continue;
        const std::uint64_t table = u64(h + 0x48);
        const std::uint32_t count = std::min<std::uint32_t>(u32(h + 0x50), 128);
        const std::uint32_t size = u32(h + 0x54);
        if (size < 128 || size > 1024 || table > std::numeric_limits<std::uint64_t>::max() / sector)
            break;
        Reader reader(&disk);
        std::vector<std::uint8_t> entries(static_cast<std::size_t>(count) * size);
        if (!reader.read(table * sector, entries.data(), entries.size()))
            break;
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const std::uint8_t *entry = entries.data() + static_cast<std::size_t>(i) * size;
            if (std::all_of(entry, entry + 16, [](std::uint8_t b) { return b == 0; }))
                continue;
            const std::uint64_t lba = u64(entry + 32);
            if (lba <= std::numeric_limits<std::uint64_t>::max() / sector &&
                read_boot(disk, lba * sector, &geometry))
                spots.push_back(NtfsSpot{"p" + std::to_string(i + 1), lba * sector});
        }
        break;
    }
    return spots;
}

struct NtfsFile::Impl
{
    NtfsVolume::Impl *volume = nullptr;
    Attribute data;
    std::size_t hint = 0;
};

NtfsFile::NtfsFile() = default;
NtfsFile::~NtfsFile() = default;

bool NtfsFile::open(NtfsVolume *volume, std::uint64_t record)
{
    impl_.reset();
    if (volume == nullptr || !volume->impl_)
        return false;
    auto file = std::make_unique<Impl>();
    file->volume = volume->impl_.get();
    if (!file->volume->load(record, kData, u"", &file->data) || !file->data.found ||
        (file->data.flags & (kCompressedFlag | kEncryptedFlag)) != 0)
        return false;
    impl_ = std::move(file);
    return true;
}

std::uint64_t NtfsFile::size() const
{
    return impl_ ? impl_->data.size : 0;
}

int NtfsFile::read(std::uint64_t at, std::uint8_t *buffer, std::uint32_t size)
{
    if (!impl_)
        return -EBADF;
    const Attribute &data = impl_->data;
    if (at >= data.size || size == 0)
        return 0;
    const auto take = static_cast<std::size_t>(
        std::min<std::uint64_t>({size, data.size - at, std::uint64_t{1} << 30}));
    if (data.resident)
    {
        if (at + take > data.value.size())
            return -EIO;
        std::memcpy(buffer, data.value.data() + at, take);
        return static_cast<int>(take);
    }
    // Past the written part a file reads as zeros.
    const std::size_t real =
        at >= data.initialized
            ? 0
            : static_cast<std::size_t>(std::min<std::uint64_t>(take, data.initialized - at));
    if (real > 0 && !impl_->volume->read_runs(data.runs, at, buffer, real, &impl_->hint))
        return -EIO;
    std::memset(buffer + real, 0, take - real);
    return static_cast<int>(take);
}

} // namespace hui::media
