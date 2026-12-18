# Custom Library for CrossInk 2.0.0 / X4 Pro

This is a personal modification of CrossInk, based on the official `v2.0.0`
commit `d53849e1c620b7d600d9fe02b544fdf1534d4f51`. The FreeInk SDK remains at
`f7fa9b6871192ea27d8aa37a03beaa749462c3ab`.

Only the Library interface, its navigation, and Library preference storage are
changed. Home, reading, reading statistics, transfer, and the existing Files
activity have no intentional behavior changes.

## Library behavior

- Library opens with Series, Authors, and SD Folders tabs and an All Books tile.
- Collection tiles show up to three covers with the first volume in front,
  a theme nameplate, and counts from the existing reading statistics.
- Series and Authors use the existing Library metadata. The SD Folders tab lists
  directories containing indexed books. It does not move files or replace Files.
- Series metadata takes priority. Books without a series appear directly in topic
  tiles in the Series tab, using the first EPUB subject as their topic; missing
  subjects appear under Unclassified. Topic and series names cannot merge their
  memberships. Refresh after updating EPUB metadata to move a book into its series.
- Collection and All Books screens start with Series ascending sorting. Cover
  grids work with every existing sort method, subject to that method's meaning:
  Recently Opened contains books already in the existing recent history.
- Refresh, Search, Settings, Display, and Show Files remain available.
- Tap the genre dropdown on a Book Card to assign one primary Library genre.
  The picker offers twelve common genres, up to 32 other genres already in the
  index, Add a genre for a custom name, and Use book's metadata to restore the
  embedded value. Next/Previous on a book card also opens the picker on buttons.
  Saving updates the index and topic tiles immediately; if the book leaves its
  current topic, the parent returns to the collection tiles. Series always win.
  These are Library-only assignments, saved as checked 116-byte records under
  `/.crosspoint/library-genres/`, with temporary/backup replacement. EPUBs,
  their hashes and reading state are unchanged. Keep this folder in SD backups;
  assignments follow the book path, so moving/renaming a book needs reassignment.
  Refresh, restarts, EPUB replacements at the same path and deleting the EPUB
  rendering cache retain the assignment. Picker labels are allocated only for
  the dialog; no new catalog or per-book string array stays resident in RAM.
  Library index V7 retains the original source genre so Restore remains correct
  after cached rebuilds. Older indexes upgrade without deleting reader caches.
- Book view, grid dimensions, and shelf theme are Library-specific settings.
  Available grids are 2 x 2, 3 x 2, 2 x 3, 3 x 3, 4 x 2, 2 x 4 and 4 x 3;
  saved 3 x 4 and 4 x 4 choices migrate to 3 x 2. Shelf books have clear space
  at both plank ends; shelf groups vary their alignment and spacing. Finished
  spines have shaded bindings, raised bands and inset title panels. Autumn
  wallpaper is lighter, with clear label panels. The book hint strip is removed.
  Grid size appears in Shelf and Covers; List density appears in List. Show
  series tags and Show genre tags control metadata labels. Theme, background
  and ornament controls remain available because they also affect collections.
  Grid dimensions mean columns by rows, defaulting to 3 by 2.
- Shelf, Covers and List work with every sort. Shelf mixes tightly grouped
  finished-book spines, face-out covers and ornaments on shared wooden planks,
  following the v6 reference. Columns cap face-out covers per shelf; rows set
  the number of shelves. Covers keeps its regular grid and title labels.
  Binding heights and widths vary decoratively, without inventing page counts.
- Finished means either the explicit Finished flag or saved progress that
  rounds to 100%. Spines, finished counts and Hide Finished use the same rule.
- Missing authors appear in Unknown Author without clearing other collections.
  The generated root My Clippings.txt export is excluded from the Library index
  and Library recent view; it remains available through Files and Clippings.
- Themes are Cozy Nook (default) and Autumn Harvest, using original v6 artwork.
  Existing Autumn settings keep their original ID; removed themes use Cozy.
  Wallpaper reaches the screen edges behind the footer and page controls.
  Background can
  be Illustrated, Quiet or Off. Ornaments and status badges have separate toggles.
- First tap selects a book and opens its Book Card popup: cover, author, a short
  EPUB description, series/genre tags and saved progress, with Read this book and
  Close buttons. Missing descriptions have a plain fallback. Long press retains
  the original book actions. Every short book tap opens its card, including an
  already-selected book. Read this book (or the cover inside the card) opens the
  reader. Tapping the collection name in the header opens its summary, including All Books.
- The landing header opens the current-reading card. The collection title inside a
  collection or All Books opens a summary of that view. Cards overlay the shelf
  without changing its layout; Back or tapping outside closes them. Refresh
  invalidates the cached card so replacing an EPUB at the same path reloads its
  metadata. Paragraphs and line breaks retain word spacing in descriptions. Descriptions
  use a larger 10-point Library bitmap font, left alignment and extra line spacing.
- Shelf arrangements are stable when revisiting a page. Ornaments cycle through
  fitting artwork across pages and can sit left, right or between book groups.
  Decorative offsets do not change pagination, book order or completion status.
  Four fixed row plans use 112 bytes of stack, with no new heap allocation,
  bitmap assets, background task or display refresh. Topic grouping streams the
  existing Series and Genre permutations in two linear passes when needed,
  reusing 12-byte collection slots and the completion cache.
- Tall two-column shelves use larger covers and distribute their book groups.
  Collections open with one tap. First, previous, next and last page controls remain available.

The collection cache holds compact book references using the existing
PSRAM-aware allocator. Thumbnail work is limited to the visible page, processes
one thumbnail between input checks, reuses exact-size disk caches, and requests
one repaint after a cold cover batch. Cached percentages are read with the
visible rows, so warm cover caches do not queue an extra repaint. There is no
animation or periodic refresh. Book Card metadata is read on demand into one
bounded record, with a 512-byte description limit and no extra framebuffer or
reader-cache format change. Browsing an unopened cover does not add a recent
history entry. Battery life still needs measurement on a physical reader.
Two themes use 74,276 bytes
of packed flash masks with no SVG parser, runtime resize, animation or extra
framebuffer. Library text uses four small one-bit bitmap font sizes in flash,
registered only for the Library visit. It does not activate a scalable font
workspace. C3 devices alias their existing bitmap fonts to stay within the app
partition. Exact finished counts read cached statistics once per book per
Library visit, then reuse two completion bits per indexed book. Refresh and
book actions invalidate that cache. At the 32,767-book index limit, status and
page arrays need at most about 28 KiB in addition to collection references;
PSRAM is preferred and allocation failure falls back to fixed cover pages.

## Build and cloud download

The `Custom Library for X4 Pro` GitHub Actions workflow uses Ubuntu 24.04 and
Python 3.12. It runs on `main` (the custom Library's home branch), the
`feat/library-collections-x4-pro` and `chore/merge-upstream-v2.0.0` branches or by manual dispatch. It checks the
base and SDK, applies clang-format 21 to changed C++ files, runs native tests and
cppcheck, checks the shared code with a C3 build, then builds `x4-pro` and the
native X4 Pro simulator. Simulator checks use generated books in a temporary
card and capture actual one-bit Library output; no personal books are included.

Successful runs provide the `crossink-2.0.0-library.11-x4-pro` artifact containing:

- `firmware-x4-pro-v2.0.0-library.11.bin`: the X4 Pro application image.
- `SHA256SUMS.txt` and `manifest.json`: integrity and build provenance.
- `source.patch`: the exact patch against the pinned base, including formatting
  applied during the build.
- `native-library-review/`: native screenshots and the verification log.

The workflow does not publish a release or flash a device. Actions artifacts
expire after 30 days and GitHub may require sign-in to download them. The logs
artifact does not contain installable firmware.

## Install after a successful build

This custom firmware has not been tested on a physical reader. A successful
compile and automated checks cannot establish e-ink appearance, touch behavior,
image decoding on hardware, or battery usage.

1. Back up the complete SD card, including hidden `.crosspoint` and CrossInk
   settings/statistics files. Keep an official X4 Pro firmware image for rollback.
2. Download and extract the successful firmware artifact. Verify the `.bin`
   against `SHA256SUMS.txt`. Use only the X4 Pro application image.
3. Copy the `.bin` to the SD card and safely eject it.
4. On the reader, open Settings, System, SD Card Firmware Update, then select the
   custom `.bin`. Keep the reader charged and allow the update to finish.
5. Open Library and tap Refresh once so any retained older index drops the
   clipping export. Verify Authors, including Unknown Author, and a book showing
   100% progress as a spine in Shelf view. Open one
   collection, try Title, Series, and Recently Opened sorting, and change the
   grid size, the two shelf themes, backgrounds and ornaments in Library Settings.
6. Tap a book to inspect its card, close it with Back, then reopen it from the
   shelf. Check Read this book, the landing current-reading header and a
   collection title. Verify that the shelf stays in place under the card.
7. Check Search, Refresh, file-type toggles, Back navigation, and saved settings
   after a restart. Confirm an unopened cover did not add a recent-history entry.
   Check an existing book's progress, bookmarks, and reading statistics.

This change does not intentionally reset reading data. Keep book paths and the
hidden SD state when installing. A backup remains the recovery source if a
custom build misbehaves.

## Differences from upstream

Outside the Library, this fork keeps two reader behaviors from CrossInk v1.6.1
that v2.0.0 changed. Each changed line carries a `Fork:` comment, so
`git grep -n "Fork:" src` lists them. When merging a future CrossInk release,
check whether upstream changed these areas, then decide whether to keep this
version or take upstream's by deleting the `Fork:` lines.

| Behavior | This fork | CrossInk v2.0.0 | Code |
| --- | --- | --- | --- |
| Opening an EPUB, including after wake | `Loading` appears when the book's CSS cache is missing, outdated or not confirmed complete. New books show `Indexing`. Books with every cache ready open without a notice. A `book.bin` left by an older firmware re-indexes without a notice. | `Loading` appears on every open unless Quick Resume kept the page on screen. | `ReaderActivity::loadEpub` in `src/activities/reader/ReaderActivity.cpp` |
| Look Up Word, then touching a word | The definition opens when the finger lifts. Without a dictionary, the Look Up and Clip toolbar appears. Dragging a toolbar handle still shows the toolbar. | The Look Up and Clip toolbar appears first. | `lookupOnTouchRelease_` in `src/activities/reader/DictionaryWordSelectActivity.{h,cpp}` |

Long-press Text, the button-driven Look Up Word path and Create Clipping keep
upstream behavior. A definition still offers Create Clipping.

On X4 Pro, Settings > Display also shows **Sunlight Fading Fix** (off by
default). Turning it on powers the panel's high-voltage circuit off after every
refresh and disables background page refresh, which may save battery at the
cost of slower page turns. Upstream hides it on X4 Pro (`fadingFixSupported`).

## Future CrossInk updates

Installing official firmware replaces this custom interface. The source patch
can be reapplied or rebased onto a future release and then rebuilt. Compatibility
with a future release requires checking that release; it is not automatic.
