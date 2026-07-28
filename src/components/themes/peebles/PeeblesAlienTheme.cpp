#include "PeeblesAlienTheme.h"

#include <GfxRenderer.h>
#include <HalGPIO.h>
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "RecentBooksStore.h"
#include "components/UITheme.h"
#include "components/icons/book.h"
#include "components/icons/book24.h"
#include "components/icons/bookText.h"
#include "components/icons/bookText24.h"
#include "components/icons/bookmark.h"
#include "components/icons/cover.h"
#include "components/icons/file24.h"
#include "components/icons/folder.h"
#include "components/icons/folder24.h"
#include "components/icons/hotspot.h"
#include "components/icons/image24.h"
#include "components/icons/library.h"
#include "components/icons/recent.h"
#include "components/icons/settings2.h"
#include "components/icons/text24.h"
#include "components/icons/transfer.h"
#include "components/icons/wifi.h"
#include "fontIds.h"

// Internal constants
namespace {
constexpr int hPaddingInSelection = 8;
constexpr int cornerRadius = 99; // 6
constexpr int cornerRadiusBook = 24; // new
constexpr int topHintButtonY = 345;
constexpr int maxListValueWidth = 200;
constexpr int mainMenuIconSize = 32;
constexpr int listIconSize = 24;
constexpr int mainMenuColumns = 2;
int coverWidth = 0;

const uint8_t* iconForName(UIIcon icon, int size) {
  if (size == 24) {
    switch (icon) {
      case UIIcon::Folder:
        return Folder24Icon;
      case UIIcon::Text:
        return Text24Icon;
      case UIIcon::Image:
        return Image24Icon;
      case UIIcon::Book:
        return BookText24Icon;
      case UIIcon::File:
        return File24Icon;
      default:
        return nullptr;
    }
  } else if (size == 32) {
    switch (icon) {
      case UIIcon::Folder:
        return FolderIcon;
      case UIIcon::Book:
        return BookTextIcon;
      case UIIcon::Recent:
        return RecentIcon;
      case UIIcon::Settings:
        return Settings2Icon;
      case UIIcon::Transfer:
        return TransferIcon;
      case UIIcon::Library:
        return LibraryIcon;
      case UIIcon::Wifi:
        return WifiIcon;
      case UIIcon::Hotspot:
        return HotspotIcon;
      case UIIcon::Bookmark:
        return BookmarkIcon;
      default:
        return nullptr;
    }
  }
  return nullptr;
}
}  // namespace

void PeeblesAlienTheme::fillBatteryIcon(const GfxRenderer& renderer, Rect rect, uint16_t percentage) const {
  const bool charging = gpio.isUsbConnected();

  if (charging) {
    // Solid fill when charging so lightning bolt is visible
    renderer.fillRect(rect.x + 2, rect.y + 2, rect.width - 5, rect.height - 4);
    drawBatteryLightningBolt(renderer, rect.x + 4, rect.y + 2);
  } else {
    if (percentage > 10) {
      renderer.fillRect(rect.x + 2, rect.y + 2, 3, rect.height - 4);
    }
    if (percentage > 40) {
      renderer.fillRect(rect.x + 6, rect.y + 2, 3, rect.height - 4);
    }
    if (percentage > 70) {
      renderer.fillRect(rect.x + 10, rect.y + 2, 3, rect.height - 4);
    }
  }
}

void PeeblesAlienTheme::drawHeader(const GfxRenderer& renderer, Rect rect, const char* title, const char* subtitle) const {
  renderer.fillRect(rect.x, rect.y, rect.width, rect.height, false);

  const bool showBatteryPercentage =
      SETTINGS.hideBatteryPercentage != CrossPointSettings::HIDE_BATTERY_PERCENTAGE::HIDE_ALWAYS;

  // Position icon at right edge, drawBatteryRight will place text to the left
  const int batteryX = rect.x + rect.width - 12 - PeeblesAlienMetrics::values.batteryWidth;
  drawBatteryRight(renderer,
                   Rect{batteryX, rect.y + 5, PeeblesAlienMetrics::values.batteryWidth, PeeblesAlienMetrics::values.batteryHeight},
                   showBatteryPercentage);

  int maxTitleWidth = title != nullptr ? renderer.getTextWidth(ZALANDOEX_12_FONT_ID, title, EpdFontFamily::BOLD) : 0;
  int maxSubtitleWidth =
      subtitle != nullptr ? renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, subtitle, EpdFontFamily::REGULAR) : 0;

  // Available space is the distance between the side paddings, and a with side padding between title and subtitle.
  /*
  const int availableSpace = rect.width - PeeblesAlienMetrics::values.contentSidePadding * 3;

  if (maxTitleWidth + maxSubtitleWidth > availableSpace) {
    if ((maxTitleWidth > availableSpace / 2) && (maxSubtitleWidth > availableSpace / 2)) {
      // Both are wider then half the space, truncate both.
      maxTitleWidth = availableSpace / 2;
      maxSubtitleWidth = availableSpace / 2;
    } else {
      // Truncate the the longest one
      if (maxTitleWidth > maxSubtitleWidth) {
        maxTitleWidth = availableSpace - maxSubtitleWidth;
      } else {
        maxSubtitleWidth = availableSpace - maxTitleWidth;
      }
    }
  }
  */

  if (title) {
    auto truncatedTitle = renderer.truncatedText(ZALANDOEX_12_FONT_ID, title, rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, EpdFontFamily::BOLD);
    renderer.drawCenteredText(ZALANDOEX_12_FONT_ID, // rect.x + PeeblesAlienMetrics::values.contentSidePadding,
                      rect.y + PeeblesAlienMetrics::values.batteryBarHeight + 3, truncatedTitle.c_str(), true,
                      EpdFontFamily::BOLD);

    renderer.wrappedText(ZALANDOEX_12_FONT_ID, truncatedTitle.c_str(), rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, 2, EpdFontFamily::BOLD);
    // renderer.drawLine(rect.x, rect.y + rect.height - 3, rect.x + rect.width - 1, rect.y + rect.height - 3, 3, true);
  }

  if (subtitle) {
    auto truncatedSubtitle = renderer.truncatedText(CHICAGO_SMALL_FONT_ID, subtitle, rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, EpdFontFamily::REGULAR);
    int truncatedSubtitleWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, truncatedSubtitle.c_str());
    renderer.drawCenteredText(CHICAGO_SMALL_FONT_ID, // rect.x + rect.width - PeeblesAlienMetrics::values.contentSidePadding - truncatedSubtitleWidth,
                      rect.y + PeeblesAlienMetrics::values.batteryBarHeight + 3 + renderer.getLineHeight(ZALANDOEX_12_FONT_ID), truncatedSubtitle.c_str(), true);
  }
}

void PeeblesAlienTheme::drawSubHeader(const GfxRenderer& renderer, Rect rect, const char* label, const char* rightLabel) const {
  int currentX = rect.x + PeeblesAlienMetrics::values.contentSidePadding;
  int rightSpace = PeeblesAlienMetrics::values.contentSidePadding;
  if (rightLabel) {
    auto truncatedRightLabel = renderer.truncatedText(CHICAGO_SMALL_FONT_ID, rightLabel, maxListValueWidth, EpdFontFamily::REGULAR);
    int rightLabelWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, truncatedRightLabel.c_str());
    renderer.drawText(CHICAGO_SMALL_FONT_ID, rect.x + rect.width - PeeblesAlienMetrics::values.contentSidePadding - rightLabelWidth,
                      rect.y + 7, truncatedRightLabel.c_str());
    rightSpace += rightLabelWidth + hPaddingInSelection;
  }

  auto truncatedLabel = renderer.truncatedText(
      SEN_10_FONT_ID, label, rect.width - PeeblesAlienMetrics::values.contentSidePadding - rightSpace, EpdFontFamily::REGULAR);
  if (rightLabel) {
    renderer.drawText(SEN_10_FONT_ID, currentX, rect.y, truncatedLabel.c_str(), true, EpdFontFamily::REGULAR);
  } else {
    renderer.drawCenteredText(SEN_10_FONT_ID, rect.y, truncatedLabel.c_str(), true, EpdFontFamily::REGULAR);
  }

  // renderer.drawLine(rect.x, rect.y + rect.height - 1, rect.x + rect.width - 1, rect.y + rect.height - 1, true);
  
  int radius = 40;
  renderer.drawArc(radius, rect.x + radius, rect.y + rect.height + radius, -1, -1, 1, true);
  renderer.drawArc(radius, rect.width - radius - 2, rect.y + rect.height + radius, 1, -1, 1, true);
  renderer.drawLine(radius, rect.y + rect.height, rect.x + rect.width - radius, rect.y + rect.height, true);
}

void PeeblesAlienTheme::drawTabBar(const GfxRenderer& renderer, Rect rect, const std::vector<TabInfo>& tabs,
                           bool selected) const {
  int tileX = rect.x + PeeblesAlienMetrics::values.contentSidePadding;
  int currentX = tileX + hPaddingInSelection;
  
  renderer.fillRoundedRect(tileX, 
                            rect.y, 
                            rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, 
                            rect.height, 
                            cornerRadius, Color::XLightGray);
  if (selected) {
  } else { /*
    renderer.fillRoundedRectWithShadow(tileX, 
                                        rect.y, rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, 
                                        rect.height, 
                                        cornerRadius, Color::White, 0, 4, Color::XLightGray);
    renderer.drawRoundedRect(tileX, 
                             rect.y, 
                             rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding, 
                             rect.height, 1, 
                             cornerRadius, true);
    */
  }


  for (const auto& tab : tabs) {
    const int textWidth = renderer.getTextWidth(SEN_10_FONT_ID, tab.label, EpdFontFamily::REGULAR);

    if (tab.selected) {
      if (selected) {
        renderer.fillRoundedRectWithShadow(currentX, 
                                 rect.y + hPaddingInSelection, 
                                 textWidth + 4 * hPaddingInSelection, 
                                 rect.height - 2 * hPaddingInSelection,
                                 cornerRadius, Color::White, 2, 4, Color::LightGray);
        renderer.drawRoundedRect(currentX,
                                 rect.y + hPaddingInSelection, 
                                 textWidth + 4 * hPaddingInSelection, 
                                 rect.height - 2 * hPaddingInSelection, 1,
                                 cornerRadius, true);
      } else {
        renderer.fillRoundedRect(currentX, 
                                 rect.y + hPaddingInSelection, 
                                 textWidth + 4 * hPaddingInSelection, 
                                 rect.height - 2 * hPaddingInSelection, 
                                 cornerRadius, Color::DarkGray);
        // Top Section Divider
        // renderer.drawLine(currentX, rect.y + rect.height - 3, currentX + textWidth + 2 * hPaddingInSelection, rect.y + rect.height - 3, 2, true);
      }
    }

    renderer.drawText(SEN_10_FONT_ID, currentX + 2 * hPaddingInSelection, rect.y + 2 * hPaddingInSelection + 2, tab.label, (!tab.selected || selected),
                      (tab.selected && selected) ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);

    currentX += textWidth + PeeblesAlienMetrics::values.tabSpacing + 3 * hPaddingInSelection;
  }
  
  // Bottom Section Divider
  // renderer.drawLine(rect.x, rect.y + rect.height - 1, rect.x + rect.width - 1, rect.y + rect.height - 1, true);
}

bool PeeblesAlienTheme::tabIndexFromPoint(const GfxRenderer& renderer, const Rect rect, const std::vector<TabInfo>& tabs,
                                  const int x, const int y, int& index) const {
  if (tabs.empty() || y < rect.y || y >= rect.y + rect.height) {
    return false;
  }

  int currentX = rect.x + PeeblesAlienMetrics::values.contentSidePadding;
  for (size_t i = 0; i < tabs.size(); i++) {
    const int textWidth = renderer.getTextWidth(SEN_10_FONT_ID, tabs[i].label, EpdFontFamily::REGULAR);
    const int tabWidth = textWidth + 2 * hPaddingInSelection;
    const int left = (i == 0) ? rect.x : currentX - PeeblesAlienMetrics::values.tabSpacing / 2;
    const int right = currentX + tabWidth + PeeblesAlienMetrics::values.tabSpacing / 2;
    if (x >= left && x < right) {
      index = static_cast<int>(i);
      return true;
    }
    currentX += tabWidth + PeeblesAlienMetrics::values.tabSpacing;
  }

  return false;
}

int PeeblesAlienTheme::getListRowStep(bool hasSubtitle) const {
  int rowHeight = (hasSubtitle) ? PeeblesAlienMetrics::values.listWithSubtitleRowHeight : PeeblesAlienMetrics::values.listRowHeight;
  return rowHeight;
}

int PeeblesAlienTheme::getListPageItems(int contentHeight, bool hasSubtitle) const {
  const int rowStep = getListRowStep(hasSubtitle);
  if (rowStep <= 0) return 1;
  return std::max(1, contentHeight / rowStep);
}

void PeeblesAlienTheme::drawList(const GfxRenderer& renderer, Rect rect, int itemCount, int selectedIndex,
                         const std::function<std::string(int index)>& rowTitle,
                         const std::function<std::string(int index)>& rowSubtitle,
                         const std::function<UIIcon(int index)>& rowIcon,
                         const std::function<std::string(int index)>& rowValue, bool highlightValue,
                         const std::function<bool(int index)>& rowDimmed) const {
  int rowHeight =
      (rowSubtitle != nullptr) ? PeeblesAlienMetrics::values.listWithSubtitleRowHeight : PeeblesAlienMetrics::values.listRowHeight;
  int pageItems = rowHeight > 0 ? std::max(1, rect.height / rowHeight) : 1;

  const int totalPages = (itemCount + pageItems - 1) / pageItems;
  if (totalPages > 1) {
    const int scrollAreaHeight = rect.height;

    // Draw scroll bar
    const int scrollBarHeight = (scrollAreaHeight * pageItems) / itemCount;
    const int currentPage = selectedIndex / pageItems;
    const int scrollBarY = rect.y + ((scrollAreaHeight - scrollBarHeight) * currentPage) / (totalPages - 1);
    const int scrollBarX = rect.x + rect.width - PeeblesAlienMetrics::values.scrollBarRightOffset;
    renderer.drawLine(scrollBarX, rect.y, scrollBarX, rect.y + scrollAreaHeight, true);
    renderer.fillRect(scrollBarX - PeeblesAlienMetrics::values.scrollBarWidth, scrollBarY, PeeblesAlienMetrics::values.scrollBarWidth,
                      scrollBarHeight, true);
  }

  // Draw selection
  int contentWidth =
      rect.width -
      (totalPages > 1 ? (PeeblesAlienMetrics::values.scrollBarWidth + PeeblesAlienMetrics::values.scrollBarRightOffset) : 1);
  if (selectedIndex >= 0) {
    renderer.fillRoundedRect(
        rect.x + PeeblesAlienMetrics::values.contentSidePadding, rect.y + selectedIndex % pageItems * rowHeight,
        contentWidth - PeeblesAlienMetrics::values.contentSidePadding * 2, rowHeight, cornerRadius, Color::LightGray);
  }

  int textX = rect.x + PeeblesAlienMetrics::values.contentSidePadding + hPaddingInSelection;
  int textWidth = contentWidth - PeeblesAlienMetrics::values.contentSidePadding * 2 - hPaddingInSelection * 2;
  int iconSize;
  if (rowIcon != nullptr) {
    iconSize = (rowSubtitle != nullptr) ? mainMenuIconSize : listIconSize;
    textX += iconSize + hPaddingInSelection;
    textWidth -= iconSize + hPaddingInSelection;
  }

  // Draw all items
  const auto pageStartIndex = selectedIndex / pageItems * pageItems;
  int iconY = (rowSubtitle != nullptr) ? 16 : 10;
  for (int i = pageStartIndex; i < itemCount && i < pageStartIndex + pageItems; i++) {
    const int itemY = rect.y + (i % pageItems) * rowHeight;
    int rowTextWidth = textWidth;

    // Draw name
    int valueWidth = 0;
    std::string valueText = "";
    if (rowValue != nullptr) {
      valueText = rowValue(i);
      valueText = renderer.truncatedText(SEN_10_FONT_ID, valueText.c_str(), maxListValueWidth);
      valueWidth = renderer.getTextWidth(SEN_10_FONT_ID, valueText.c_str()) + hPaddingInSelection;
      rowTextWidth -= valueWidth;
    }

    auto itemName = rowTitle(i);
    auto item = renderer.truncatedText(SEN_10_FONT_ID, itemName.c_str(), rowTextWidth, EpdFontFamily::BOLD);
    renderer.drawText(SEN_10_FONT_ID, textX, itemY + 7, item.c_str(), true, EpdFontFamily::BOLD);

    // Apply checkerboard dither to create gray text effect for dimmed items
    if (rowDimmed && rowDimmed(i) && i != selectedIndex) {
      const int titleWidth = renderer.getTextWidth(SEN_10_FONT_ID, item.c_str(), EpdFontFamily::BOLD);
      const int lineH = renderer.getLineHeight(SEN_10_FONT_ID);
      for (int py = itemY + 7; py < itemY + 7 + lineH; py++)
        for (int px = textX; px < textX + titleWidth; px++)
          if ((px + py) % 2 == 0) renderer.drawPixel(px, py, false);
    }

    if (rowIcon != nullptr) {
      UIIcon icon = rowIcon(i);
      const uint8_t* iconBitmap = iconForName(icon, iconSize);
      if (iconBitmap != nullptr) {
        renderer.drawIcon(iconBitmap, rect.x + PeeblesAlienMetrics::values.contentSidePadding + hPaddingInSelection,
                          itemY + iconY, iconSize);
      }
    }

    if (rowSubtitle != nullptr) {
      // Draw subtitle
      std::string subtitleText = rowSubtitle(i);
      auto subtitle = renderer.truncatedText(SEN_10_FONT_ID, subtitleText.c_str(), rowTextWidth);
      renderer.drawText(SEN_10_FONT_ID, textX, itemY + 30, subtitle.c_str(), true);
    }

    // Draw value
    if (!valueText.empty()) {
      if (i == selectedIndex && highlightValue) {
        renderer.fillRoundedRect(
            rect.x + contentWidth - PeeblesAlienMetrics::values.contentSidePadding - hPaddingInSelection - valueWidth, itemY,
            valueWidth + hPaddingInSelection, rowHeight, cornerRadius, Color::Black);
      }

      int valueY = itemY + 6;
      if (rowSubtitle != nullptr) {
        valueY = itemY + 16;
      }
      renderer.drawText(SEN_10_FONT_ID, rect.x + contentWidth - PeeblesAlienMetrics::values.contentSidePadding - valueWidth,
                        valueY, valueText.c_str(), !(i == selectedIndex && highlightValue), (i ==selectedIndex && highlightValue) ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
    }
  }
}

void PeeblesAlienTheme::drawButtonHints(GfxRenderer& renderer, const char* btn1, const char* btn2, const char* btn3,
                                const char* btn4) const {
  if (gpio.hasTouch()) {
    return;
  }

  const GfxRenderer::Orientation orig_orientation = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);

  const int pageHeight = renderer.getScreenHeight();
  constexpr int buttonWidth = 80;
  constexpr int smallButtonHeight = 15;
  constexpr int buttonHeight = PeeblesAlienMetrics::values.buttonHintsHeight;
  constexpr int buttonY = PeeblesAlienMetrics::values.buttonHintsHeight;  // Distance from bottom
  constexpr int textYOffset = 7;                                  // Distance from top of button to text baseline
  // X3 has wider screen in portrait (528 vs 480), use more spacing
  constexpr int x4ButtonPositions[] = {58, 146, 254, 342};
  constexpr int x3ButtonPositions[] = {65, 157, 291, 383};
  const int* buttonPositions = gpio.deviceIsX3() ? x3ButtonPositions : x4ButtonPositions;
  const char* labels[] = {btn1, btn2, btn3, btn4};

  for (int i = 0; i < 4; i++) {
    const int x = buttonPositions[i];
    if (labels[i] != nullptr && labels[i][0] != '\0') {
      // Draw the filled background and border for a FULL-sized button
      renderer.fillRoundedRect(x, pageHeight - buttonY, buttonWidth, buttonHeight, cornerRadius, Color::White);
      // renderer.drawRoundedRect(x, pageHeight - buttonY, buttonWidth, buttonHeight, 1, cornerRadius, true, true, false, false, true);
      const int textWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, labels[i]);
      const int textX = x + (buttonWidth - 1 - textWidth) / 2;
      renderer.drawText(CHICAGO_SMALL_FONT_ID, textX, pageHeight - buttonY + textYOffset, labels[i]);
    } else {
      // Draw the filled background and border for a SMALL-sized button
      renderer.fillRoundedRect(x, pageHeight - smallButtonHeight, buttonWidth, smallButtonHeight, cornerRadius,
                               Color::White);
      renderer.drawRoundedRect(x, pageHeight - smallButtonHeight, buttonWidth, smallButtonHeight, 1, cornerRadius, true,
                               true, false, false, true);
    }
  }

  renderer.setOrientation(orig_orientation);
}

void PeeblesAlienTheme::drawSideButtonHints(const GfxRenderer& renderer, const char* topBtn, const char* bottomBtn) const {
  if (gpio.hasTouch()) {
    return;
  }

  const int screenWidth = renderer.getScreenWidth();
  constexpr int buttonWidth = PeeblesAlienMetrics::values.sideButtonHintsWidth;  // Width on screen (height when rotated)
  constexpr int buttonHeight = 78;                                       // Height on screen (width when rotated)
  constexpr int buttonMargin = 0;

  if (gpio.deviceIsX3()) {
    // X3 layout: Up on left side, Down on right side, positioned higher
    constexpr int x3ButtonY = 155;

    if (topBtn != nullptr && topBtn[0] != '\0') {
      renderer.drawRoundedRect(buttonMargin, x3ButtonY, buttonWidth, buttonHeight, 1, cornerRadius, false, true, false,
                               true, true);
      const int textWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, topBtn);
      renderer.drawTextRotated90CW(CHICAGO_SMALL_FONT_ID, buttonMargin, x3ButtonY + (buttonHeight + textWidth) / 2, topBtn);
    }

    if (bottomBtn != nullptr && bottomBtn[0] != '\0') {
      const int rightX = screenWidth - buttonWidth;
      renderer.drawRoundedRect(rightX, x3ButtonY, buttonWidth, buttonHeight, 1, cornerRadius, true, false, true, false,
                               true);
      const int textWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, bottomBtn);
      renderer.drawTextRotated90CW(CHICAGO_SMALL_FONT_ID, rightX, x3ButtonY + (buttonHeight + textWidth) / 2, bottomBtn);
    }
  } else {
    // X4 layout: Both buttons stacked on right side
    const char* labels[] = {topBtn, bottomBtn};
    const int x = screenWidth - buttonWidth;

    if (topBtn != nullptr && topBtn[0] != '\0') {
      renderer.drawRoundedRect(x, topHintButtonY, buttonWidth, buttonHeight, 1, cornerRadius, true, false, true, false,
                               true);
    }

    if (bottomBtn != nullptr && bottomBtn[0] != '\0') {
      renderer.drawRoundedRect(x, topHintButtonY + buttonHeight + 5, buttonWidth, buttonHeight, 1, cornerRadius, true,
                               false, true, false, true);
    }

    for (int i = 0; i < 2; i++) {
      if (labels[i] != nullptr && labels[i][0] != '\0') {
        const int y = topHintButtonY + (i * buttonHeight) + 5;
        const int textWidth = renderer.getTextWidth(CHICAGO_SMALL_FONT_ID, labels[i]);
        renderer.drawTextRotated90CW(CHICAGO_SMALL_FONT_ID, x, y + (buttonHeight + textWidth) / 2, labels[i]);
      }
    }
  }
}

void PeeblesAlienTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                    const int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                    bool& bufferRestored, std::function<bool()> storeCoverBuffer) const {
  const int tileWidth = rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding;
  const int tileHeight = rect.height;
  const int tileY = rect.y;
  const bool hasContinueReading = !recentBooks.empty();
  if (coverWidth == 0) {
    coverWidth = PeeblesAlienMetrics::values.homeCoverHeight * 0.6;
  }

  // Draw book card regardless, fill with message based on `hasContinueReading`
  // Draw cover image as background if available (inside the box)
  // Only load from SD on first render, then use stored buffer
  if (hasContinueReading) {
    RecentBook book = recentBooks[0];
    if (!coverRendered) {
      std::string coverPath = book.coverBmpPath;
      bool hasCover = true;
      int tileX = tileWidth / 2 - coverWidth / 2 - hPaddingInSelection + PeeblesAlienMetrics::values.contentSidePadding;
      if (coverPath.empty()) {
        hasCover = false;
      } else {
        const std::string coverBmpPath = UITheme::getCoverThumbPath(coverPath, PeeblesAlienMetrics::values.homeCoverHeight);

        // First time: load cover from SD and render
        HalFile file;
        if (Storage.openFileForRead("HOME", coverBmpPath, file)) {
          Bitmap bitmap(file);
          if (bitmap.parseHeaders() == BmpReaderError::Ok) {
            coverWidth = bitmap.getWidth();
            tileX = tileWidth / 2 - coverWidth / 2 - hPaddingInSelection + PeeblesAlienMetrics::values.contentSidePadding;
            renderer.fillRoundedRectWithShadow(tileX + hPaddingInSelection, 
                                               tileY + hPaddingInSelection, 
                                               coverWidth,
                                               PeeblesAlienMetrics::values.homeCoverHeight, 
                                               cornerRadiusBook + 20, 
                                               Color::Black, 0, 8, Color::LightGray);
            renderer.fillRect(tileX + hPaddingInSelection, 
                              tileY + hPaddingInSelection, 
                              coverWidth, 
                              PeeblesAlienMetrics::values.homeCoverHeight, 
                              false); // white
            renderer.drawBitmap(bitmap, 
                                tileX + hPaddingInSelection, 
                                tileY + hPaddingInSelection, 
                                coverWidth,
                                PeeblesAlienMetrics::values.homeCoverHeight);
            renderer.maskRoundedRectOutsideCorners(tileX + hPaddingInSelection, 
                                                   tileY + hPaddingInSelection, 
                                                   coverWidth, 
                                                   PeeblesAlienMetrics::values.homeCoverHeight,
                                                   cornerRadiusBook);
          } else {
            hasCover = false;
          }
          file.close();
        }
      }

      // Outline
      renderer.drawRoundedRect(tileX + hPaddingInSelection, tileY + hPaddingInSelection, coverWidth,
                        PeeblesAlienMetrics::values.homeCoverHeight, 1, cornerRadiusBook, true);

      if (!hasCover) {
        // Render empty cover
        renderer.fillRect(tileX + hPaddingInSelection,
                          tileY + hPaddingInSelection + (PeeblesAlienMetrics::values.homeCoverHeight / 3), 
                          coverWidth,
                          2 * PeeblesAlienMetrics::values.homeCoverHeight / 3, 
                          true);
        renderer.drawIcon(CoverIcon, tileX + hPaddingInSelection + 24, tileY + hPaddingInSelection + 24, 32);
      }

      coverBufferStored = storeCoverBuffer();
      coverRendered = coverBufferStored;  // Only consider it rendered if we successfully stored the buffer
    }

    bool bookSelected = (selectorIndex == 0);

    int tileX = tileWidth / 2 - coverWidth / 2 - hPaddingInSelection + PeeblesAlienMetrics::values.contentSidePadding;
    int textWidth = tileWidth - 2 * hPaddingInSelection - PeeblesAlienMetrics::values.verticalSpacing;

    auto titleLines = renderer.wrappedText(ZALANDOEX_12_FONT_ID, book.title.c_str(), textWidth, 2, EpdFontFamily::BOLD);

    auto author = renderer.truncatedText(SEN_10_FONT_ID, book.author.c_str(), textWidth);
    const int titleLineHeight = renderer.getLineHeight(ZALANDOEX_12_FONT_ID);
    const int titleBlockHeight = titleLineHeight * static_cast<int>(titleLines.size());
    const int authorHeight = book.author.empty() ? 0 : (renderer.getLineHeight(SEN_10_FONT_ID) * 3 / 2);
    const int totalBlockHeight = titleBlockHeight + authorHeight;
    int titleY = tileY + 2 * PeeblesAlienMetrics::values.verticalSpacing + PeeblesAlienMetrics::values.homeCoverHeight;
    const int textX = tileX + hPaddingInSelection + PeeblesAlienMetrics::values.verticalSpacing;
    for (const auto& line : titleLines) {
      renderer.drawCenteredText(ZALANDOEX_12_FONT_ID, titleY, line.c_str(), true, EpdFontFamily::BOLD);
      titleY += titleLineHeight;
    }
    if (!book.author.empty()) {
      titleY += renderer.getLineHeight(SEN_10_FONT_ID) / 4;
      renderer.drawCenteredText(SEN_10_FONT_ID, titleY, author.c_str(), true);
    }

    if (bookSelected) {
      // Draw selection box
      renderer.fillRectDither(tileX, tileY, hPaddingInSelection, PeeblesAlienMetrics::values.homeCoverHeight, Color::DarkGray);
      renderer.fillRectDither(tileX + coverWidth + hPaddingInSelection, tileY, hPaddingInSelection, PeeblesAlienMetrics::values.homeCoverHeight, Color::DarkGray);
      renderer.fillRectDither(tileX, tileY, coverWidth + 2 * hPaddingInSelection, hPaddingInSelection, Color::DarkGray);
      renderer.fillRectDither(tileX, tileY + PeeblesAlienMetrics::values.homeCoverHeight + hPaddingInSelection, coverWidth + 2 * hPaddingInSelection, hPaddingInSelection, Color::DarkGray);
      renderer.maskRoundedRectOutsideCorners(tileX + hPaddingInSelection, tileY + hPaddingInSelection, 
                                             coverWidth, 
                                             PeeblesAlienMetrics::values.homeCoverHeight,
                                             cornerRadiusBook,
                                             Color::DarkGray);
      renderer.maskRoundedRectOutsideCorners(tileX, tileY, 
                                             coverWidth + 2 * hPaddingInSelection, 
                                             PeeblesAlienMetrics::values.homeCoverHeight + 2 * hPaddingInSelection,
                                             cornerRadiusBook + hPaddingInSelection, 
                                             Color::White);
      renderer.drawRoundedRect(tileX + hPaddingInSelection, tileY + hPaddingInSelection, coverWidth,
                        PeeblesAlienMetrics::values.homeCoverHeight, 4, cornerRadiusBook, false);
      renderer.drawCenteredText(SEN_10_FONT_ID, titleY + 50 + (titleLines.size() > 1 ? 0 : renderer.getLineHeight(ZALANDOEX_12_FONT_ID)), "Continue reading", true, EpdFontFamily::BOLD);
    }

  } else {
    drawEmptyRecents(renderer, rect);
  }
}

void PeeblesAlienTheme::drawEmptyRecents(const GfxRenderer& renderer, const Rect rect) const {
  constexpr int padding = 48;
  renderer.drawText(ZALANDOEX_12_FONT_ID, rect.x + padding,
                    rect.y + rect.height / 2 - renderer.getLineHeight(ZALANDOEX_12_FONT_ID) - 2, tr(STR_NO_OPEN_BOOK), true,
                    EpdFontFamily::BOLD);
  renderer.drawText(SEN_10_FONT_ID, rect.x + padding, rect.y + rect.height / 2 + 2, tr(STR_START_READING), true);
}

void PeeblesAlienTheme::drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                               const std::function<std::string(int index)>& buttonLabel,
                               const std::function<UIIcon(int index)>& rowIcon) const {
  const int menuWidth = rect.width - 2 * PeeblesAlienMetrics::values.contentSidePadding * 4; // x4 to increase contentSidePadding for menu
  renderer.fillRoundedRect(rect.x + PeeblesAlienMetrics::values.contentSidePadding * 4, 
                           rect.y, 
                           menuWidth, 
                           PeeblesAlienMetrics::values.menuRowHeight + 2 * hPaddingInSelection, 
                           cornerRadius,
                           Color::XLightGray);

  // DEBUG GRAY-DIENT TEST
  /*
  renderer.fillRectDither(rect.x + 0 * 40, rect.y - 40, 40, 40, Color::White);
  renderer.fillRectDither(rect.x + 1 * 40, rect.y - 40, 40, 40, Color::XLightGray);
  renderer.fillRectDither(rect.x + 2 * 40, rect.y - 40, 40, 40, Color::LightGray);
  renderer.fillRectDither(rect.x + 3 * 40, rect.y - 40, 40, 40, Color::Gray);
  renderer.fillRectDither(rect.x + 4 * 40, rect.y - 40, 40, 40, Color::DarkGray);
  renderer.fillRectDither(rect.x + 5 * 40, rect.y - 40, 40, 40, Color::XDarkGray);
  renderer.fillRectDither(rect.x + 6 * 40, rect.y - 40, 40, 40, Color::Black);
  */// END OF DEBUG TEST

  for (int i = 0; i < buttonCount; ++i) {
    int tileWidth = PeeblesAlienMetrics::values.menuRowHeight;
    Rect tileRect = Rect{rect.x + (PeeblesAlienMetrics::values.contentSidePadding * 4) + hPaddingInSelection + i * (tileWidth + PeeblesAlienMetrics::values.menuSpacing),
                         rect.y + hPaddingInSelection, 
                         tileWidth,
                         PeeblesAlienMetrics::values.menuRowHeight};

    const bool selected = selectedIndex == i;

    std::string labelStr = buttonLabel(i);
    const char* label = labelStr.c_str();
    int textX = tileRect.x + 16;
    const int lineHeight = renderer.getLineHeight(SEN_10_FONT_ID);
    const int iconY = tileRect.y + (PeeblesAlienMetrics::values.menuRowHeight - mainMenuIconSize) / 2;
    const int textY = tileRect.y - 1.5 * lineHeight;

    // renderer.drawText(ZALANDOEX_12_FONT_ID, textX, textY, label, true);

    if (selected) {
      //renderer.fillRoundedRect(tileRect.x, tileRect.y, tileRect.width, tileRect.height, cornerRadius, Color::White);
      renderer.fillRoundedRectWithShadow(tileRect.x, tileRect.y, tileRect.width, tileRect.height, cornerRadius, Color::White, 2, 6, Color::LightGray);
      renderer.drawRoundedRect(tileRect.x, tileRect.y, tileRect.width, tileRect.height, 1, cornerRadius, true);
      renderer.drawCenteredText(SEN_10_FONT_ID, textY, label, true, EpdFontFamily::BOLD);
    }

    if (rowIcon != nullptr) {
      UIIcon icon = rowIcon(i);
      const uint8_t* iconBitmap = iconForName(icon, mainMenuIconSize);
      if (iconBitmap != nullptr) {
        renderer.drawIcon(iconBitmap, textX, iconY, mainMenuIconSize);
        textX += mainMenuIconSize + hPaddingInSelection + 2;
      }
    }
  }
}
