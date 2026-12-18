#pragma once

#include <FreeInkApp.h>
#include <FreeInkUIGfxRenderer.h>
#include <LibraryBuilder.h>
#include <LibraryIndexFile.h>
#include <LibrarySort.h>

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "LibraryInputBuffer.h"
#include "LibraryShelfLayout.h"
#include "RecentBadgeWork.h"
#include "RecentBooksStore.h"
#include "activities/Activity.h"
#include "activities/home/FinishedBookCache.h"
#include "components/OptionPopup.h"
#include "components/SwipeDeleteRow.h"
#include "util/ButtonNavigator.h"

class LibraryActivity final : public Activity {
 public:
  LibraryActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  void onFrontlightPanelClosed() override;
  bool blocksGlobalInput() const override { return actionPopup.isActive() || bookCardActive; }

#ifdef SIMULATOR
  size_t simulatorPendingInputs() const { return pendingInput.size(); }
  int simulatorSelection() const { return selection; }
  int simulatorRowCount() const { return rowCount(); }
  int simulatorTopIndex() const { return topIndex; }
  const std::string& simulatorQuery() const { return query; }
  uint8_t simulatorSort() const { return static_cast<uint8_t>(sort); }
  bool simulatorDescending() const { return descending; }
  void simulatorSelectRow(int row) {
    selection = CONTROL_COUNT + row;
    reloadAfterBookAction();
  }
  void simulatorOpenContextMenu() { showBookActionMenu(selection - CONTROL_COUNT); }
  bool simulatorReadBook(int row, RecentBook& book) { return readBook(row, book); }
  void simulatorSetView(uint8_t method, bool reverse, const std::string& search = "") {
    collectionsVisible = false;
    collectionScope = CollectionKind::All;
    sort = static_cast<Sort>(method);
    descending = reverse;
    query = search;
    refreshIndexIfNeeded();
    resetViewport();
  }
  void simulatorRefresh() { refreshLibrary(); }
#endif

 private:
  enum class Sort : uint8_t { DateAdded, Title, AuthorLast, AuthorFirst, RecentlyRead, Series, Genre };
  enum class CollectionKind : uint8_t { All, Series, Authors, Folders, Topics };
  struct CollectionSlot {
    uint16_t leader = 0;
    uint16_t count = 0;
    uint16_t completed = 0;
    uint16_t covers[3]{};
    // Ordinals are below 32767; use the spare bit to distinguish a topic from
    // a same-named series without increasing the per-collection allocation.
    uint16_t leaderOrdinal() const { return leader & 0x7fff; }
    bool isTopic() const { return (leader & 0x8000) != 0; }
  };
  static_assert(sizeof(CollectionSlot) == 12, "Collection cache holds references, not book metadata");
  // One 12-byte slot per potential group, held in PSRAM through the existing
  // BookArray allocator when available. No full-library strings or bitmaps.
  // Allocation failure leaves All Books accessible rather than aborting.
  library::BookArray<CollectionSlot> collections;
  uint16_t collectionCapacity = 0;
  uint16_t collectionCount = 0;
  CollectionKind collectionTab = CollectionKind::Series;
  CollectionKind collectionScope = CollectionKind::All;
  bool collectionsVisible = true;
  bool collectionsFailed = false;
  int collectionPageStart = 0;
  int collectionSelection = 0;
  int loadedCollectionPage = -1;
  int nextCollectionCover = 0;
  int16_t collectionCoverWidth = 0;
  int16_t collectionCoverHeight = 0;
  bool collectionCoversChanged = false;
  bool gridCoversChanged = false;
  uint16_t allBookCovers[3]{};
  uint8_t allBookCoverCount = 0;
  uint16_t allCompleted = 0;
  // Two bits per indexed book: known + finished. Loaded once per Library visit,
  // reused across tabs/sorts, invalidated by Refresh and existing book actions.
  library::BookArray<uint8_t> completionBits;
  uint16_t completionBookCount = 0;
  bool completionUnavailable = false;
  // /.crosspoint folder names, listed once per completion pass instead of SD lookups per book.
  std::vector<std::string> cacheDirNames;
  bool cacheDirListed = false;
  // One finished bit per current sorted/filtered row, plus u16 page starts.
  // Prefer PSRAM, bound to the index ceiling, release all onExit.
  library::BookArray<uint8_t> rowCompletion;
  library::BookArray<uint16_t> bookPages;
  int bookPageCount = 1;
  int bookPageIndex = 0;
  int pageCacheWidth = 0, pageCacheHeight = 0;
  bool pageCacheValid = false;
  bool pageCacheFallback = false;
  struct BookCell {
    int16_t row, x, y, width, height, line;
    bool spine, completed;
  };
  BookCell bookCells[library_shelf::MAX_VISIBLE_BOOKS]{};
  int8_t pageProgress[library_shelf::MAX_VISIBLE_BOOKS]{};
  uint8_t visibleBookCount = 0;
  // Reused across scans/draws; never retain a title or thumbnail for every book.
  std::string collectionKey;
  std::string collectionTitle;
  std::string collectionScratch;
  std::string thumbnailScratch;
  // Existing index lookup API batches 16 histories per scan. Keep its 288-byte
  // scratch in the activity rather than adding it to the small task stack.
  library::BookIdentity recentIdentities[library::LibraryIndexFile::MAX_IDENTITY_LOOKUPS]{};
  uint16_t recentIdentityRows[library::LibraryIndexFile::MAX_IDENTITY_LOOKUPS]{};
  // Touch header controls precede the book rows; button-only navigation visits books directly.
  static constexpr int CONTROL_COUNT = 8;
  using UiApp = freeink::ui::FreeInkApp<48, 5>;  // One handler per ACTION_* id (5).
  freeink::ui::GfxRendererTarget uiTarget;
  UiApp app;
  SwipeDeleteRow swipeDelete;
  ButtonNavigator buttonNavigator;
  freeink::ui::ListNav listNav;
  OptionPopup actionPopup;
  library::LibraryIndexFile index{true};  // Reuse one decoded display row across its labels, icon and group.
  Sort sort = Sort::RecentlyRead;
  bool descending = true;
  int selection = CONTROL_COUNT;
  bool showSelection = true;
  int topIndex = 0;
  int gridPageStart = 0;
  int loadedGridPageStart = -1;
  int nextGridCoverRow = -1;
  bool gridCoverAdded = false;
  int16_t gridCoverWidth = 0;
  int16_t gridCoverHeight = 0;
  bool uiReady = false;
  bool initialScanPending = false;
  bool confirmLongPressCaptured = false;
  bool ignoreConfirmRelease = false;
  // Set when the Back press that cancelled a scan is still held.
  bool ignoreBackRelease = false;
  // Back held when a scan starts belongs to whatever opened Library (a reader
  // long-press shortcut, say); only a fresh press after its release cancels.
  bool scanBackHeldAtStart = false;
  // A cancelled scan stays cancelled for this visit: sort changes and book
  // actions show the previous index instead of starting the scan again.
  bool scanCancelledThisVisit = false;
  // These fields belong only to the input task, including during rendering.
  LibraryInputBuffer pendingInput;
  bool inputOverflow = false;
  bool touchTracking = false;
  int touchStartX = 0;
  int touchStartY = 0;
  int touchLastX = 0;
  int touchLastY = 0;
  bool scanFailed = false;
  StrId scanFailureText = StrId::STR_LIBRARY_SCAN_FAILED;
  bool filterFailed = false;
  bool pendingCacheDeletedFeedback = false;
  unsigned long cacheDeletedFeedbackShowTime = 0;
  std::string query;
  // Searches and filters keep one bit per indexed book plus a running count per
  // 256-book block: about 4 KiB at the format ceiling, where a u16 per match
  // would need 64 KiB of contiguous C3 heap. Bits are positions in filterOrder.
  static constexpr uint16_t FILTER_BLOCK_ROWS = 256;
  std::unique_ptr<uint8_t[]> filterBits;
  std::unique_ptr<uint16_t[]> filterRanks;
  library::SortOrder filterOrder = library::SortOrder::TitleAsc;
  uint16_t filterSourceCount = 0;
  uint16_t filteredCount = 0;
  // Indices into the bounded recent-books history, independent of the Library index.
  uint16_t recentRows[RecentBooksStore::MAX_RECENT_BOOKS]{};
  size_t recentCount = 0;
  // SDK rowProvider consumes the strings before asking for the next row.
  // Reuse one row instead of retaining every title/author in the library.
  RecentBook rowScratch;
  struct BookCardData {
    RecentBook book;
    std::string description, series, genre, seriesPosition;
    std::vector<std::string> titleLines, descriptionLines, authors;
    freeink::ui::Rect dialog{}, openButton{}, closeButton{}, genreButton{}, cover{};
    int total = 0, finished = 0;
    float percent = -1;
    int coverTask = 0, previewCount = 0, pressed = 0;
    bool summary = false, current = false, metadata = false, repaint = false;
  };
  // One optional card, allocated only on demand; no library-wide blurbs or
  // background snapshot. The parent is repainted before the popup overlay.
  std::unique_ptr<BookCardData> bookCard;
  bool bookCardActive = false;
  std::string groupHeading;
  std::string previousGroupScratch;
  std::string groupKeyScratch;
  std::string previousGroupKeyScratch;
  std::string seriesScratch;
  std::string genreScratch;
  std::string subtitleScratch;
  // Finished state for recently drawn rows, keyed by a path hash so sort,
  // filter and search changes cannot mislabel a row. Index rows use the stored
  // path hash, so cache hits do not read the full path. Any dialog or the
  // frontlight panel clears it because they can change a book's status.
  FinishedBookCache finishedCache;
  RecentBadgeWork recentBadgeWork;
  uint32_t recentBadgeIdleSince = 0;
  bool isFinishedRow(int row);
  void resolveRecentBadgeWhileIdle();

  static void listScreen(UiApp::ScreenType& screen, void* user);
  static void onDeleteEvent(const freeink::ui::ActionEvent& event, void* user);
  static void onRowEvent(const freeink::ui::ActionEvent& event, void* user);
  static void onControlEvent(const freeink::ui::ActionEvent& event, void* user);
  static void onCollectionEvent(const freeink::ui::ActionEvent& event, void* user);
  static void onCardEvent(const freeink::ui::ActionEvent& event, void* user);
  void showBookCard(int row);
  void bindBookCard(bool current);
  void showSummaryCard();
  void showCurrentBookCard();
  bool allocateBookCard();
  void prepareBookCard();
  void drawBookCard();
  void loadBookCardCovers();
  void handleBookCardInput(const LibraryInputBuffer::Event& input);
  void closeBookCard();
  struct GenreChoices {
    std::vector<std::string> labels;
    std::array<uint16_t, 32> extras{};
    size_t extraCount = 0;
    uint8_t selected = 0;
  };
  GenreChoices genrePickerChoices();
  void openGenrePicker();
  void saveBookGenre(const RecentBook& book, const std::string& genre, bool useMetadata = false);
  static void provideRow(void* user, uint16_t row, freeink::ui::ListItem& item);
  void buildListScreen(UiApp::ScreenType& screen);
  void buildGrid(UiApp::ScreenType& screen);
  void invalidateBookPages();
  void ensureBookPages(int width, int height);
  bool completedOrdinal(uint16_t ordinal);
  bool bookFinished(const RecentBook& book);
  bool hasCacheDir(const std::string& path);
  bool completedRow(int row);
  int spineTitleWidth(int row);
  void invalidateCompletion();
  int pageStartForRow(int row) const;
  void moveBookPage(int direction);
  void drawBookPager(UiApp::ScreenType& screen, const freeink::ui::Rect& area, int current, int total);
  void drawBookLabel(const char* text, int font, int x, int y, int width, bool centered = false);
  void formatBookMetadata(int row, bool includeAuthor);
  void buildCollectionScreen(UiApp::ScreenType& screen);
  void buildCollections();
  void enterCollections(CollectionKind tab);
  void enterCollection(int slot);
  void returnToCollections();
  void handleCollectionInput(const LibraryInputBuffer::Event& input);
  bool readCollectionValue(const library::ClixRecord& record, CollectionKind kind, std::string& value);
  bool matchesCollection(const library::ClixRecord& record);
  bool readIndexedBook(uint16_t ordinal, RecentBook& book);
  bool collectionLabel(const CollectionSlot& slot, std::string& value);
  void loadCollectionPageCovers();
  void changeCollectionPage(int direction);
  int gridColumns() const;
  int gridRows() const;
  int gridPageSize() const;
  void cachedThumbnailPath(const RecentBook& book, int width, int height, std::string& out) const;
  bool drawCachedCover(const RecentBook& book, int x, int y, int width, int height);
  bool prepareCover(const RecentBook& book, int width, int height);
  void loadGridPageCovers();
  bool gridEnabled() const;
  void buildSortHeader(UiApp::ScreenType& screen);
  const char* sortLabel() const;
  library::SortOrder indexOrder() const;
  int rowCount() const;
  uint16_t ordinalForRow(int row);
  uint16_t filteredSourceRow(uint16_t row) const;
  bool readBook(int row, RecentBook& book, bool fullPath = true);
  uint32_t groupForRow(int row);
  uint16_t dateGroupForRow(int row);
  bool metadataGroupForRow(int row, std::string& out);
  bool hasActiveFilter() const;
  void latchInput();
  void queueInput(LibraryInputBuffer::Type type, int x = -1, int y = -1);
  void handleInput(const LibraryInputBuffer::Event& input);
  void refreshIndexIfNeeded(bool showScanning = false);
  bool rebuildIndex(bool showScanning);
  void drawScanScreen(const char* message) const;
  bool scanTouchEnabled() const;
  static bool scanCancelRequested(void* context);
  static void onScanProgress(void* context, const library::BuildProgress& progress);
  void readRecentBook(size_t historyRow, RecentBook& book) const;
  void resolveRecents();
  static uint8_t visibleLibraryFileTypes();
  void applyFilter();
  void resetViewport();
  void reloadAfterBookAction();
  void openBook(int row);
  void openSortPicker(int selectedIndex = -1);
  void openMenu();
  void refreshLibrary();
  void openSearch();
  void openSettings();
  void activateControl(int control);
  // Owns the allocation-failure check and render lock for every child result.
  void openDialog(std::unique_ptr<Activity>&& activity, ActivityResultHandler handler);
  void promptDeleteBook(const RecentBook& book);
  void promptRemoveBook(const std::string& path, const std::string& title);
  void showBookActionMenu(size_t bookIndex, bool ignoreInitialConfirmRelease = false);
#ifdef SIMULATOR
  void runSimulatorLibraryReview();
#endif
};
