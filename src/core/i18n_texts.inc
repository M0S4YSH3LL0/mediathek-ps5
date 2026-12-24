// Mediathek - The table of texts: id, English, German.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Included twice by i18n.hpp / i18n.cpp. "{}" marks where a time, a name or a
// number goes in (format()). To add a language, add a column here and a
// Language in i18n.hpp.

// ---- shelves and pages
HUI_TEXT(shelf_continue, "Continue Watching", "Weiterschauen")
HUI_TEXT(shelf_recent, "Recently Added", "Neu hinzugefügt")
HUI_TEXT(shelf_all, "All Movies", "Alle Filme")
HUI_TEXT(shelf_yours, "Your Movies", "Deine Filme")
HUI_TEXT(decade, "{}s", "{}er")
HUI_TEXT(tab_home, "Home", "Start")
HUI_TEXT(tab_movies, "Movies", "Filme")
HUI_TEXT(tab_series, "Series", "Serien")
HUI_TEXT(shelf_all_series, "All Series", "Alle Serien")

// ---- the launch intro: one slogan under the wordmark, a different one each start (upper case
// on screen). The first ones turn "you'll own nothing and be happy" round.
HUI_TEXT(slogan_youll_own, "You\xE2\x80\x99ll own everything and be happy.", "Dir geh\xC3\xB6rt alles. Und du bist gl\xC3\xBC" "cklich.")
HUI_TEXT(slogan_nothing_expires, "Nothing expires.", "Hier l\xC3\xA4uft nichts ab.")
HUI_TEXT(slogan_no_subscription, "No subscription. No algorithm. Just your films.", "Kein Abo. Kein Algorithmus. Nur deine Filme.")
HUI_TEXT(slogan_streaming_yours, "Streaming, but it\xE2\x80\x99s yours.", "Wie Streaming. Nur geh\xC3\xB6rt\xE2\x80\x99s dir.")
HUI_TEXT(slogan_never_gone, "Never leaves the catalogue.", "Fliegt nie aus dem Katalog.")
HUI_TEXT(series_one, "1 series", "1 Serie")
HUI_TEXT(series_many, "{} series", "{} Serien")
HUI_TEXT(seasons_one, "1 season", "1 Staffel")
HUI_TEXT(seasons_many, "{} seasons", "{} Staffeln")
HUI_TEXT(episodes_one, "1 episode", "1 Folge")
HUI_TEXT(episodes_many, "{} episodes", "{} Folgen")
HUI_TEXT(season_n, "Season {}", "Staffel {}")
HUI_TEXT(specials, "Specials", "Specials")
HUI_TEXT(episode_n, "Episode {}", "Folge {}")
HUI_TEXT(movies_one, "1 movie", "1 Film")
HUI_TEXT(movies_many, "{} movies", "{} Filme")
HUI_TEXT(scanning, "Scanning\xE2\x80\xA6", "Suche\xE2\x80\xA6")
HUI_TEXT(sorted_by, "Sorted by {}", "Sortiert nach {}")
HUI_TEXT(sort_title, "title", "Titel")
HUI_TEXT(sort_newest, "newest", "Neueste")
HUI_TEXT(sort_year, "year", "Jahr")

// ---- search on the Movies page
HUI_TEXT(search_title, "Search movies", "Filme suchen")
HUI_TEXT(search_placeholder, "Type a title", "Titel eingeben")
HUI_TEXT(search_do, "Search", "Suchen")
HUI_TEXT(search_cancel, "Cancel", "Abbrechen")
HUI_TEXT(search_space, "Space", "Leerzeichen")
HUI_TEXT(search_active, "Search: {}", "Suche: {}")
HUI_TEXT(search_none, "No movie matches your search", "Kein Film passt zu deiner Suche")
HUI_TEXT(search_none_hint, "Change the search or press Back to see all movies",
         "\xC3\x84ndere die Suche oder dr\xC3\xBC" "cke Zur\xC3\xBC" "ck f\xC3\xBCr alle Filme")
HUI_TEXT(search_title_series, "Search series", "Serien suchen")
HUI_TEXT(search_none_series, "No series matches your search", "Keine Serie passt zu deiner Suche")
HUI_TEXT(search_none_series_hint, "Change the search or press Back to see all series",
         "\xC3\x84ndere die Suche oder dr\xC3\xBC" "cke Zur\xC3\xBC" "ck f\xC3\xBCr alle Serien")
HUI_TEXT(no_series, "No series found", "Keine Serien gefunden")
HUI_TEXT(no_series_hint, "Put each series in its own folder in tvshows or series",
         "Lege jede Serie in einen eigenen Ordner in tvshows oder series")
HUI_TEXT(hint_search, "Search", "Suchen")

// ---- the settings page
HUI_TEXT(settings_title, "Settings", "Einstellungen")
HUI_TEXT(settings_saved, "Changes are saved automatically",
         "\xC3\x84nderungen werden automatisch gespeichert")
HUI_TEXT(settings_on, "On", "An")
HUI_TEXT(settings_off, "Off", "Aus")
HUI_TEXT(settings_general, "General", "Allgemein")
HUI_TEXT(settings_ui_sounds, "UI sounds", "Men\xC3\xBCt\xC3\xB6ne")
HUI_TEXT(settings_ui_sounds_hint, "Clicks and chimes when you move around the app",
         "Klicks und T\xC3\xB6ne beim Navigieren in der App")
HUI_TEXT(settings_appearance, "Appearance", "Darstellung")
HUI_TEXT(settings_version, "Version", "Version")
HUI_TEXT(settings_built, "built", "gebaut")
HUI_TEXT(settings_author, "Author", "Autor")
HUI_TEXT(settings_pin_billboard, "Fixed billboard", "Feste Titelanzeige")
HUI_TEXT(settings_pin_billboard_hint, "The billboard stays in place while you scroll the shelves",
         "Die Titelanzeige bleibt beim Bl\xC3\xA4ttern durch die Regale stehen")
HUI_TEXT(settings_details_wallpaper, "Wallpaper on the details page",
         "Hintergrundbild auf der Detailseite")
HUI_TEXT(settings_details_wallpaper_hint, "Off: only the film's colour fills the page",
         "Aus: nur die Farbe des Films f\xC3\xBCllt die Seite")
HUI_TEXT(settings_home_shelves, "Shelves on Home", "Regale auf der Startseite")
HUI_TEXT(settings_home_shelves_hint,
         "Continue Watching always stays. Own collections: Recently Added, collections, All Movies",
         "Weiterschauen bleibt immer. Eigene Sammlungen: Neu hinzugef\xC3\xBC" "gt, Sammlungen, "
         "Alle Filme")
HUI_TEXT(settings_home_shelves_all, "All", "Alle")
HUI_TEXT(settings_home_shelves_own, "Own collections only", "Nur eigene Sammlungen")
HUI_TEXT(settings_home_shelves_genres, "Genres only", "Nur Genres")
HUI_TEXT(settings_home_shelves_decades, "Decades only", "Nur Jahrzehnte")
HUI_TEXT(settings_ui_language, "App language", "Sprache der App")
HUI_TEXT(settings_language_auto, "Automatic", "Automatisch")
HUI_TEXT(settings_playback, "Playback", "Wiedergabe")
HUI_TEXT(settings_force_subtitles, "Force subtitles", "Untertitel erzwingen")
HUI_TEXT(settings_force_subtitles_hint, "A film with subtitles starts with them on",
         "Filme mit Untertiteln starten mit eingeschalteten Untertiteln")
HUI_TEXT(settings_subtitle_language, "Subtitle language", "Untertitelsprache")
HUI_TEXT(settings_subtitle_language_hint, "Chosen first when a film has subtitles in it",
         "Wird zuerst gew\xC3\xA4hlt, wenn ein Film Untertitel in dieser Sprache hat")
HUI_TEXT(settings_subtitle_none, "None", "Keine")
HUI_TEXT(settings_subtitle_source, "Subtitle source", "Untertitelquelle")
HUI_TEXT(settings_subtitle_source_hint, "Tracks inside the film, .srt files beside it, or both",
         "Spuren im Film, .srt-Dateien daneben oder beides")
HUI_TEXT(settings_subtitle_source_embedded, "Embedded only", "Nur eingebettete")
HUI_TEXT(settings_subtitle_source_srt, "SRT only", "Nur SRT")
HUI_TEXT(settings_hdr_output, "HDR output", "HDR-Ausgabe")
HUI_TEXT(settings_hdr_output_hint, "HDR films reach an HDR TV as HDR. Off: always converted to SDR",
         "HDR-Filme gehen als HDR an einen HDR-Fernseher. Aus: immer in SDR")
HUI_TEXT(settings_group_subtitles, "Subtitles", "Untertitel")
HUI_TEXT(settings_group_audio, "Audio", "Ton")
HUI_TEXT(settings_group_video, "Video", "Bild")
HUI_TEXT(settings_audio_language, "Audio language", "Tonsprache")
HUI_TEXT(settings_audio_language_hint,
         "The track a film starts with. Automatic: the file's choice. Missing: English first",
         "Die Tonspur, mit der ein Film beginnt. Automatisch: die der Datei. Fehlt sie: Englisch")
HUI_TEXT(settings_audio_output, "Audio output", "Tonausgabe")
HUI_TEXT(settings_audio_stereo, "Stereo", "Stereo")
HUI_TEXT(settings_audio_output_hint,
         "5.1 and 7.1 films play on every channel. Stereo: mixed down for TV speakers and headphones",
         "5.1- und 7.1-Filme auf allen Kan\xC3\xA4len. Stereo: heruntergemischt f\xC3\xBCr TV und Kopfh\xC3\xB6rer")
HUI_TEXT(settings_group_series, "Series", "Serien")
HUI_TEXT(settings_skip_segments, "Skip intros", "Intros \xC3\xBC" "berspringen")
HUI_TEXT(settings_skip_segments_hint,
         "Intro and recap of episodes, from TheIntroDB. Needs a TMDB key",
         "Intro und R\xC3\xBC" "ckblick von Folgen, von TheIntroDB. Braucht einen TMDB-Schl\xC3\xBC" "ssel")
HUI_TEXT(settings_skip_credits, "Skip credits", "Abspann \xC3\xBC" "berspringen")
HUI_TEXT(settings_skip_credits_hint,
         "End credits of episodes, from TheIntroDB: the next episode at once, or the Up next card",
         "Abspann von Folgen, von TheIntroDB: gleich die n\xC3\xA4" "chste Folge oder die Karte Als N\xC3\xA4" "chstes")
HUI_TEXT(skip_button, "Button", "Schaltfl\xC3\xA4" "che")
HUI_TEXT(skip_automatically, "Automatically", "Automatisch")
HUI_TEXT(settings_skip_credit, "Skip times", "Intro-Zeiten")
HUI_TEXT(settings_about, "About", "\xC3\x9C" "ber")
HUI_TEXT(settings_debug, "Debug info", "Debug-Infos")
HUI_TEXT(settings_debug_hint, "Frame rate and drawing statistics in the corner of the screen",
         "Bildrate und Zeichenstatistik in der Bildschirmecke")
HUI_TEXT(settings_library, "Library", "Mediathek")
HUI_TEXT(settings_reload, "Reload all covers and infos", "Alle Cover und Infos neu laden")
HUI_TEXT(settings_reload_hint, "Fetches cover, wallpaper and description of every film from TMDB again",
         "Holt Cover, Hintergrund und Beschreibung aller Filme erneut von TMDB")
HUI_TEXT(reload_title, "Reload everything?", "Alles neu laden?")
HUI_TEXT(reload_body,
         "Covers, wallpapers and descriptions of all {} movies and series are fetched again and "
         "every file is read again. This can take a while. Pictures you put beside a film stay.",
         "Cover, Hintergr\xC3\xBCnde und Beschreibungen aller {} Filme und Serien werden erneut "
         "geholt und jede "
         "Datei wird neu gelesen. Das kann dauern. Bilder, die du neben einen Film legst, bleiben.")
HUI_TEXT(reload_do, "Reload", "Neu laden")
HUI_TEXT(reload_cancel, "Cancel", "Abbrechen")
HUI_TEXT(reload_progress, "Fetching {} covers and infos\xE2\x80\xA6",
         "Lade {} Cover und Infos\xE2\x80\xA6")
HUI_TEXT(reload_finished, "Finished fetching covers and infos", "Cover und Infos fertig geladen")
HUI_TEXT(reload_nothing, "No movies to reload", "Keine Filme zum Neuladen")
HUI_TEXT(settings_folders, "Media folders", "Mediaordner")
HUI_TEXT(settings_folders_always, "Always searched", "Immer durchsucht")
HUI_TEXT(settings_folders_default, "movies, tvshows, series on every drive",
         "movies, tvshows, series auf jedem Laufwerk")
HUI_TEXT(settings_folder_everywhere, "On every drive", "Auf jedem Laufwerk")
HUI_TEXT(settings_folder_hint,
         "{}. Automatic finds series in a folder called series or tvshows inside it",
         "{}. Automatisch findet Serien in einem Ordner namens Serien oder tvshows darin")
HUI_TEXT(folder_content_auto, "Automatic", "Automatisch")
HUI_TEXT(settings_add_folder, "Add folder", "Ordner hinzuf\xC3\xBCgen")
HUI_TEXT(settings_add_folder_hint,
         "A path such as /mnt/usb0/Media, or a name to look for on every drive",
         "Ein Pfad wie /mnt/usb0/Medien oder ein Name, der auf jedem Laufwerk gesucht wird")
HUI_TEXT(folder_prompt_title, "Add a media folder", "Mediaordner hinzuf\xC3\xBCgen")
HUI_TEXT(folder_prompt_placeholder, "/mnt/usb0/Media or Media", "/mnt/usb0/Medien oder Medien")
HUI_TEXT(folder_add, "Add", "Hinzuf\xC3\xBCgen")
HUI_TEXT(folder_cancel, "Cancel", "Abbrechen")
HUI_TEXT(folder_invalid, "That is not a folder that can be searched",
         "Diesen Ordner kann die App nicht durchsuchen")
HUI_TEXT(folder_known, "That folder is already in the list", "Der Ordner steht schon in der Liste")
HUI_TEXT(folder_full, "At most {} folders", "H\xC3\xB6" "chstens {} Ordner")
HUI_TEXT(folder_added, "Folder added. Looking for movies and series\xE2\x80\xA6",
         "Ordner hinzugef\xC3\xBCgt. Suche nach Filmen und Serien\xE2\x80\xA6")
HUI_TEXT(folder_remove_title, "Stop searching this folder?", "Diesen Ordner nicht mehr durchsuchen?")
HUI_TEXT(folder_remove_body,
         "{}\nIts movies and series leave the library. The files stay where they are.",
         "{}\nSeine Filme und Serien verschwinden aus der Mediathek. Die Dateien bleiben, wo sie "
         "sind.")
HUI_TEXT(folder_remove_do, "Remove", "Entfernen")
HUI_TEXT(folder_removed, "Folder removed. Looking for movies and series\xE2\x80\xA6",
         "Ordner entfernt. Suche nach Filmen und Serien\xE2\x80\xA6")
// Network shares (Settings > Library): a folder on a NAS or a computer, over SMB.
HUI_TEXT(settings_shares, "Network shares", "Netzwerkfreigaben")
HUI_TEXT(settings_add_share, "Add network share", "Netzwerkfreigabe hinzuf\xC3\xBCgen")
HUI_TEXT(settings_add_share_hint, "A folder on a NAS or a computer, shared over SMB",
         "Ein Ordner auf einem NAS oder Computer, per SMB freigegeben")
HUI_TEXT(settings_share_problem, "No answer at the last scan: {}",
         "Bei der letzten Suche keine Antwort: {}")
HUI_TEXT(share_server_title, "Network share: server", "Netzwerkfreigabe: Server")
HUI_TEXT(share_server_placeholder, "Its IP address, such as 192.168.1.20",
         "Seine IP-Adresse, etwa 192.168.1.20")
HUI_TEXT(share_path_title, "Network share: share and folder",
         "Netzwerkfreigabe: Freigabe und Ordner")
HUI_TEXT(share_path_placeholder, "Media/Movies, or the share alone",
         "Medien/Filme oder nur die Freigabe")
HUI_TEXT(share_user_title, "Network share: user name", "Netzwerkfreigabe: Benutzername")
HUI_TEXT(share_user_placeholder, "Empty for guest access", "Leer f\xC3\xBCr Gastzugang")
HUI_TEXT(share_password_title, "Network share: password", "Netzwerkfreigabe: Passwort")
HUI_TEXT(share_password_placeholder, "Empty when there is none", "Leer, wenn es keins gibt")
HUI_TEXT(share_next, "Next", "Weiter")
HUI_TEXT(share_back, "Back", "Zur\xC3\xBC" "ck")
HUI_TEXT(share_connect, "Connect", "Verbinden")
HUI_TEXT(share_invalid_server, "Type the server's IP address or name",
         "Gib die IP-Adresse oder den Namen des Servers ein")
HUI_TEXT(share_invalid_path, "Type the share's name, and a folder in it if you like",
         "Gib den Namen der Freigabe ein, auf Wunsch mit einem Ordner darin")
HUI_TEXT(share_known, "That share is already in the list", "Die Freigabe steht schon in der Liste")
HUI_TEXT(share_full, "At most {} network shares", "H\xC3\xB6" "chstens {} Netzwerkfreigaben")
HUI_TEXT(share_connecting_title, "Connecting\xE2\x80\xA6", "Verbinde\xE2\x80\xA6")
HUI_TEXT(share_connecting_body,
         "Looking for movies and series on {}. A NAS that is asleep takes a moment to wake.",
         "Suche nach Filmen und Serien auf {}. Ein NAS im Ruhezustand braucht einen Moment.")
HUI_TEXT(share_failed_title, "The share could not be opened",
         "Die Freigabe lie\xC3\x9F sich nicht \xC3\xB6" "ffnen")
HUI_TEXT(share_edit, "Edit", "Bearbeiten")
HUI_TEXT(share_error_unreachable,
         "Nothing answered at {}. Is it switched on and in the same network? A name such as "
         "nas.local is often not found: try its IP address.",
         "Unter {} hat nichts geantwortet. Ist es eingeschaltet und im selben Netzwerk? Ein Name "
         "wie nas.local wird oft nicht gefunden: Versuche die IP-Adresse.")
HUI_TEXT(share_error_denied, "The server refused the user name or the password.",
         "Der Server hat Benutzername oder Passwort abgelehnt.")
HUI_TEXT(share_error_no_share, "The server has no share called {}.",
         "Der Server hat keine Freigabe namens {}.")
HUI_TEXT(share_error_no_folder, "The share has no folder {}.",
         "In der Freigabe gibt es den Ordner {} nicht.")
HUI_TEXT(share_error_other, "The server said: {}", "Der Server meldet: {}")
HUI_TEXT(share_added, "Network share added: {} videos", "Netzwerkfreigabe hinzugef\xC3\xBCgt: {} Videos")
HUI_TEXT(share_remove_title, "Stop using this network share?",
         "Diese Netzwerkfreigabe nicht mehr nutzen?")
HUI_TEXT(share_removed, "Network share removed", "Netzwerkfreigabe entfernt")
HUI_TEXT(share_scan_failed, "{} did not answer. Its movies and series are left out for now",
         "{} antwortet nicht. Seine Filme und Serien fehlen vorerst")
HUI_TEXT(hint_change, "Change", "\xC3\x84ndern")
HUI_TEXT(hint_open, "Open", "\xC3\x96" "ffnen")

// ---- nothing found yet
HUI_TEXT(looking_for_media, "Looking for media\xE2\x80\xA6", "Suche nach Medien\xE2\x80\xA6")
HUI_TEXT(scan_found, "Found {}", "{} gefunden")
HUI_TEXT(no_movies_found, "No movies found", "Keine Filme gefunden")
HUI_TEXT(no_media_found, "No media found", "Keine Medien gefunden")
HUI_TEXT(put_files_in, "Put your files in a folder called movies:",
         "Lege deine Dateien in einen Ordner namens movies:")
HUI_TEXT(place_internal, "/data/movies  (internal)", "/data/movies  (intern)")
HUI_TEXT(other_folder, "Movies or series in another folder? Add it in {}.",
         "Filme oder Serien in einem anderen Ordner? F\xC3\xBCge ihn unter {} hinzu.")
// The start page with nothing found: films and series, each in its folder on a drive.
HUI_TEXT(put_media_in, "Put movies in a folder called movies, and series in one called tvshows:",
         "Lege Filme in einen Ordner namens movies und Serien in einen namens tvshows:")
HUI_TEXT(media_place_internal, "/data/movies   /data/tvshows   (internal)",
         "/data/movies   /data/tvshows   (intern)")
HUI_TEXT(media_place_usb, "/mnt/usb0/movies   /mnt/usb0/tvshows   (USB drive)",
         "/mnt/usb0/movies   /mnt/usb0/tvshows   (USB-Laufwerk)")
HUI_TEXT(media_place_extended, "/mnt/ext0/movies   /mnt/ext0/tvshows   (extended storage)",
         "/mnt/ext0/movies   /mnt/ext0/tvshows   (erweiterter Speicher)")
HUI_TEXT(series_folder, "One folder per series. A folder called series works as well as tvshows.",
         "Ein Ordner pro Serie. Ein Ordner namens series geht genauso wie tvshows.")

// ---- the billboard, the details page and its actions
HUI_TEXT(button_resume, "Resume", "Fortsetzen")
HUI_TEXT(button_play, "Play", "Abspielen")
HUI_TEXT(resume_from, "Resume from {}", "Fortsetzen ab {}")
HUI_TEXT(play_episode, "Play {}", "{} abspielen")
HUI_TEXT(resume_episode, "Resume {}", "{} fortsetzen")
HUI_TEXT(next_episode, "Next episode", "N\xC3\xA4" "chste Folge")
HUI_TEXT(previous_episode, "Previous episode", "Vorherige Folge")
HUI_TEXT(from_beginning, "From the beginning", "Von vorn")
HUI_TEXT(up_next, "Up next", "Als N\xC3\xA4" "chstes")
HUI_TEXT(starts_in, "Starts in {}", "Beginnt in {}")
HUI_TEXT(skip_intro, "Skip intro", "Intro \xC3\xBC" "berspringen")
HUI_TEXT(skip_recap, "Skip recap", "R\xC3\xBC" "ckblick \xC3\xBC" "berspringen")
HUI_TEXT(intro_skipped, "Intro skipped", "Intro \xC3\xBC" "bersprungen")
HUI_TEXT(recap_skipped, "Recap skipped", "R\xC3\xBC" "ckblick \xC3\xBC" "bersprungen")
HUI_TEXT(credits_skipped, "Credits skipped", "Abspann \xC3\xBC" "bersprungen")
HUI_TEXT(label_season, "SEASON {}", "STAFFEL {}")
HUI_TEXT(label_episode, "EPISODE {}", "FOLGE {}")
HUI_TEXT(start_over, "Start from the beginning", "Von vorn beginnen")
HUI_TEXT(mark_watched, "Mark as watched", "Als gesehen markieren")
HUI_TEXT(mark_unwatched, "Mark as not watched", "Als nicht gesehen markieren")
HUI_TEXT(refresh_info, "Refresh cover and info", "Cover & Infos neu laden")
HUI_TEXT(action_back, "Back", "Zur\xC3\xBC" "ck")
HUI_TEXT(time_left, "{} left", "noch {}")
HUI_TEXT(label_file, "FILE", "DATEI")
HUI_TEXT(label_status, "STATUS", "STATUS")
HUI_TEXT(status_watched, "Watched", "Gesehen")
HUI_TEXT(status_not_started, "Not started", "Nicht begonnen")
HUI_TEXT(status_at, "At {}", "Bei {}")
HUI_TEXT(no_description_try, "No description yet. Try \"Refresh cover and info\".",
         "Noch keine Beschreibung. Probiere \xE2\x80\x9E" "Cover & Infos neu laden"
         "\xE2\x80\x9C.")
HUI_TEXT(no_description, "No description available.", "Keine Beschreibung verf\xC3\xBC" "gbar.")

// ---- messages
HUI_TEXT(press_back_again, "Press Back again to exit", "Zum Beenden nochmals Zur\xC3\xBC" "ck dr\xC3\xBC" "cken")
HUI_TEXT(fetching_info, "Fetching cover, wallpaper and description\xE2\x80\xA6",
         "Lade Cover, Hintergrundbild und Beschreibung\xE2\x80\xA6")
HUI_TEXT(marked_watched, "Marked as watched", "Als gesehen markiert")
HUI_TEXT(marked_unwatched, "Marked as not watched", "Als nicht gesehen markiert")
HUI_TEXT(marked_show_watched, "Series marked as watched", "Serie als gesehen markiert")
HUI_TEXT(marked_show_unwatched, "Series marked as not watched",
         "Serie als nicht gesehen markiert")
HUI_TEXT(playback_unavailable, "Playback is not available", "Wiedergabe nicht verf\xC3\xBC" "gbar")
HUI_TEXT(finished, "Finished", "Beendet")
HUI_TEXT(audio_track, "Audio: {}", "Ton: {}")
HUI_TEXT(subtitles_track, "Subtitles: {}", "Untertitel: {}")
HUI_TEXT(subtitles_off, "Subtitles off", "Untertitel aus")
// Where a subtitle track is from and what kind it is, in "Subtitles: German · forced · embedded".
HUI_TEXT(subtitles_embedded, "embedded", "eingebettet")
HUI_TEXT(subtitles_srt, "SRT", "SRT")
HUI_TEXT(subtitles_sdh, "SDH", "H\xC3\xB6rgesch\xC3\xA4" "digte")
HUI_TEXT(unknown_movie, "Unknown movie", "Unbekannter Film")

// ---- button hints
HUI_TEXT(hint_choose, "Choose", "Ausw\xC3\xA4hlen")
HUI_TEXT(hint_back, "Back", "Zur\xC3\xBC" "ck")
HUI_TEXT(hint_look_again, "Look again", "Neu suchen")
HUI_TEXT(hint_add_folder, "Add folder", "Ordner hinzuf\xC3\xBCgen")
HUI_TEXT(hint_details, "Details", "Details")
HUI_TEXT(hint_play, "Play", "Abspielen")
HUI_TEXT(hint_watched, "Watched", "Gesehen")
HUI_TEXT(hint_tab, "Tab", "Reiter")
HUI_TEXT(hint_shelves, "Shelves", "Regale")
HUI_TEXT(hint_movie, "Movie", "Film")
HUI_TEXT(hint_series, "Series", "Serie")
HUI_TEXT(hint_season_episode, "Season, episode", "Staffel, Folge")
HUI_TEXT(hint_sort, "Sort", "Sortieren")
HUI_TEXT(hint_pause, "Pause", "Pause")
HUI_TEXT(hint_seek, "Seek", "Spulen")
HUI_TEXT(hint_audio, "Audio", "Ton")
HUI_TEXT(hint_subtitles, "Subtitles", "Untertitel")
HUI_TEXT(hint_stop, "Stop", "Stopp")
HUI_TEXT(hint_restart, "Restart", "Von vorn")

// ---- the player
HUI_TEXT(wont_play, "This movie will not play", "Dieser Film l\xC3\xA4sst sich nicht abspielen")
HUI_TEXT(file_not_opened, "The file could not be opened.", "Die Datei konnte nicht ge\xC3\xB6" "ffnet werden.")
HUI_TEXT(opening, "Opening\xE2\x80\xA6", "\xC3\x96" "ffne\xE2\x80\xA6")
HUI_TEXT(err_open_file, "Cannot open the file", "Datei kann nicht ge\xC3\xB6" "ffnet werden")
HUI_TEXT(err_read_file, "Cannot read the file", "Datei kann nicht gelesen werden")
HUI_TEXT(err_nothing_to_play, "Nothing to play in this file", "Nichts zum Abspielen in dieser Datei")
HUI_TEXT(err_no_picture_decoder, "No decoder for this picture format",
         "Kein Decoder f\xC3\xBC" "r dieses Bildformat")
HUI_TEXT(err_start_decoder, "Cannot start the picture decoder",
         "Bilddecoder l\xC3\xA4sst sich nicht starten")
HUI_TEXT(err_too_big, "This film is too big for the memory the app has",
         "Dieser Film ist zu gro\xC3\x9F f\xC3\xBCr den Speicher der App")

// ---- where a movie lives
HUI_TEXT(drive_internal, "Internal", "Intern")
HUI_TEXT(drive_usb, "USB {}", "USB {}")
HUI_TEXT(drive_extended, "Drive {}", "Laufwerk {}")
HUI_TEXT(drive_library, "Library", "Bibliothek")
HUI_TEXT(drive_network, "Network", "Netzwerk")
HUI_TEXT(drive_ntfs, "NTFS drive", "NTFS-Laufwerk")

// ---- the scan helper
HUI_TEXT(scan_missing, "The scanner (mt-scan.elf) is missing from the app folder.",
         "Der Scanner (mt-scan.elf) fehlt im App-Ordner.")
HUI_TEXT(scan_no_socket, "No network socket for the ELF loader.",
         "Kein Netzwerk-Socket f\xC3\xBC" "r den ELF-Loader.")
HUI_TEXT(scan_no_loader,
         "Nothing answers on port 9021: start the ELF loader (etaHEN) and press Options.",
         "Auf Port 9021 antwortet nichts: ELF-Loader (etaHEN) starten und Optionen dr\xC3\xBC"
         "cken.")
HUI_TEXT(scan_loader_closed, "The ELF loader closed the connection while the scanner was sent.",
         "Der ELF-Loader hat die Verbindung beendet, w\xC3\xA4hrend der Scanner gesendet wurde.")
HUI_TEXT(scan_running, "Scanning the drives\xE2\x80\xA6", "Laufwerke werden durchsucht\xE2\x80\xA6")
HUI_TEXT(scan_silent, "The scanner did not report back. Is the ELF loader running?",
         "Der Scanner hat sich nicht gemeldet. L\xC3\xA4uft der ELF-Loader?")

// ---- covers, wallpapers and descriptions from TMDB
HUI_TEXT(tmdb_no_key, "No TMDB_API_KEY in mediathek.env", "Kein TMDB_API_KEY in mediathek.env")
HUI_TEXT(tmdb_bad_key, "TMDB_API_KEY has characters that do not belong in a key",
         "TMDB_API_KEY enth\xC3\xA4lt Zeichen, die nicht in einen Schl\xC3\xBC" "ssel geh\xC3\xB6" "ren")
HUI_TEXT(tmdb_not_a_picture, "The service answered with something that is not a picture",
         "Der Dienst hat etwas geliefert, das kein Bild ist")
HUI_TEXT(tmdb_bad_answer, "The service answered with something unexpected",
         "Der Dienst hat etwas Unerwartetes geliefert")
HUI_TEXT(tmdb_cannot_save_cover, "Cannot save a cover: {}",
         "Cover kann nicht gespeichert werden: {}")
HUI_TEXT(tmdb_cannot_save_description, "Cannot save a description: {}",
         "Beschreibung kann nicht gespeichert werden: {}")
HUI_TEXT(tmdb_unreachable, "Could not reach the cover service: {}",
         "Cover-Dienst nicht erreichbar: {}")

// ---- what a file contains, on the details page
HUI_TEXT(label_audio, "AUDIO", "TON")
HUI_TEXT(label_subtitles, "SUBTITLES", "UNTERTITEL")
HUI_TEXT(info_reading, "Reading the file\xE2\x80\xA6", "Lese die Datei\xE2\x80\xA6")
HUI_TEXT(info_unavailable, "Not available", "Nicht verf\xC3\xBC" "gbar")
HUI_TEXT(info_none, "None", "Keine")
HUI_TEXT(lang_und, "Unknown language", "Sprache unbekannt")
HUI_TEXT(lang_eng, "English", "Englisch")
HUI_TEXT(lang_ger, "German", "Deutsch")
HUI_TEXT(lang_fre, "French", "Franz\xC3\xB6sisch")
HUI_TEXT(lang_spa, "Spanish", "Spanisch")
HUI_TEXT(lang_ita, "Italian", "Italienisch")
HUI_TEXT(lang_por, "Portuguese", "Portugiesisch")
HUI_TEXT(lang_dut, "Dutch", "Niederl\xC3\xA4ndisch")
HUI_TEXT(lang_rus, "Russian", "Russisch")
HUI_TEXT(lang_pol, "Polish", "Polnisch")
HUI_TEXT(lang_tur, "Turkish", "T\xC3\xBCrkisch")
HUI_TEXT(lang_jpn, "Japanese", "Japanisch")
HUI_TEXT(lang_kor, "Korean", "Koreanisch")
HUI_TEXT(lang_chi, "Chinese", "Chinesisch")
HUI_TEXT(lang_ara, "Arabic", "Arabisch")
HUI_TEXT(lang_hin, "Hindi", "Hindi")
HUI_TEXT(lang_swe, "Swedish", "Schwedisch")
HUI_TEXT(lang_nor, "Norwegian", "Norwegisch")
HUI_TEXT(lang_dan, "Danish", "D\xC3\xA4nisch")
HUI_TEXT(lang_fin, "Finnish", "Finnisch")
HUI_TEXT(lang_cze, "Czech", "Tschechisch")
HUI_TEXT(lang_hun, "Hungarian", "Ungarisch")
HUI_TEXT(lang_gre, "Greek", "Griechisch")
HUI_TEXT(lang_heb, "Hebrew", "Hebr\xC3\xA4isch")
HUI_TEXT(lang_ukr, "Ukrainian", "Ukrainisch")
HUI_TEXT(lang_rum, "Romanian", "Rum\xC3\xA4nisch")
HUI_TEXT(lang_tha, "Thai", "Thail\xC3\xA4ndisch")
HUI_TEXT(lang_vie, "Vietnamese", "Vietnamesisch")
HUI_TEXT(lang_ind, "Indonesian", "Indonesisch")

// ---- genres (TMDB's list)
HUI_TEXT(genre_action, "Action", "Action")
HUI_TEXT(genre_adventure, "Adventure", "Abenteuer")
HUI_TEXT(genre_animation, "Animation", "Animation")
HUI_TEXT(genre_comedy, "Comedy", "Kom\xC3\xB6" "die")
HUI_TEXT(genre_crime, "Crime", "Krimi")
HUI_TEXT(genre_documentary, "Documentary", "Dokumentarfilm")
HUI_TEXT(genre_drama, "Drama", "Drama")
HUI_TEXT(genre_family, "Family", "Familie")
HUI_TEXT(genre_fantasy, "Fantasy", "Fantasy")
HUI_TEXT(genre_history, "History", "Historie")
HUI_TEXT(genre_horror, "Horror", "Horror")
HUI_TEXT(genre_music, "Music", "Musik")
HUI_TEXT(genre_mystery, "Mystery", "Mystery")
HUI_TEXT(genre_romance, "Romance", "Liebesfilm")
HUI_TEXT(genre_scifi, "Science Fiction", "Science Fiction")
HUI_TEXT(genre_tv_movie, "TV Movie", "TV-Film")
HUI_TEXT(genre_thriller, "Thriller", "Thriller")
HUI_TEXT(genre_war, "War", "Kriegsfilm")
HUI_TEXT(genre_western, "Western", "Western")
HUI_TEXT(genre_news, "News", "Nachrichten")
HUI_TEXT(genre_reality, "Reality", "Reality")
HUI_TEXT(genre_soap, "Soap", "Seifenoper")
HUI_TEXT(genre_talk, "Talk", "Talkshow")
