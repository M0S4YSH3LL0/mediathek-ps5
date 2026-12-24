# FAQ

**The app starts but shows no films.**
The ELF loader on `127.0.0.1:9021` is not running, or no searched drive has a `movies`,
`tvshows` or `series` folder (or one of those below `mediathek`), nor one you added in
Settings. Start the loader and press **Options**. See [Your library](LIBRARY.md).

**My NAS share is not found, or its films are missing.**
Type the NAS's IP address as the server: `nas.local` and Windows network names do not resolve
on the console. The share must speak SMB 2 or 3 (SMB 1 alone is not enough), and the user
needs read access. A NAS that sleeps may answer too late for the scan: press **Options** to
scan again once it is awake. See [Network shares](LIBRARY.md#network-shares).

**Can I skip the intro at the start?**
Yes: any button (not the sticks or the d-pad) jumps to its end, where the word moves up into
the top bar.

**Nothing appears after I copy the folder.**
Wait ten seconds after the copy ends. If it still does not show, delete the title and
copy it again (see [Install](../README.md#install)).

**An update shows an old icon or will not start.**
Delete `/data/homebrew/PPSA66120`, `/user/app/PPSA66120` and `/user/appmeta/PPSA66120`,
and copy the folder again.

**There are no covers.**
Check that `mediathek.env` is in `/data/homebrew/PPSA66120/`, that the key is right
and that the console is online. If your network blocks public DNS, add `DNS_SERVER`
(see [Settings](SETTINGS.md#mediathekenv)).

**Jumping ahead takes a long time.**
Some MKV files have no seek index, so the player reads through the file to get there.
Remuxing writes one: `ffmpeg -i in.mkv -c copy out.mkv`.

**Resuming after a pause takes a moment.**
Resuming seeks again, which is slower on a slow drive.

**A film is listed but does not play.**
Its video codec is one the app cannot decode. See [Formats](PLAYBACK.md#formats).

**An episode has no Skip intro button.**
The times come from TheIntroDB, and only for a series TMDB knows, so a TMDB key is needed.
TheIntroDB may have no times for that episode yet (an episode it had nothing for is asked
again after a week), specials (season 0) are not looked up, and an episode with no number
in its name cannot be. *Skip intros* in Settings > Playback must not be *Off*.

**Skip intros is set to Automatically, but the end credits still play.**
The end credits have their own setting: *Skip credits* in Settings > Playback. Set it to
*Automatically* and the next episode starts as soon as the credits do. Only credits that run to
the end of the file count; a scene after them keeps them playing.

**Skip intro jumps to the wrong place.**
The times are for one release of the episode; another cut, or a PAL speed-up, shifts them.
Press Left to go back. Wrong times can be corrected at [theintrodb.org](https://theintrodb.org).

**Does it come with films?**
No. Use your own legally obtained copies.
