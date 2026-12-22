#include "MW_MAIN_1090_UI.h"
#include "mechwarrior/campaign_options.h"
#include "mechwarrior/campaign_pilots.h"

MwPanelDescriptor optionsPanel,restorePanel,confirmationPanel,newsMenuPanel;
MwServiceCaption optionsLabels[CAMPAIGN_OPTIONS_ROWS],confirmationLabels[4],newsMenuLabels[3];
MwServiceCaption restoreHeading,restoreCancel;
MwSaveListRow saveListRows[CAMPAIGN_SAVE_ROWS];
uint16_t saveFileHandle,saveFileCount;
const char *saveSearchFilename;
MwSaveListRow *saveListWriteRow;
char selectedSaveFilename[CAMPAIGN_SAVE_FILENAME_BYTES],saveFindPattern[6];
uint8_t saveNamePrompt[0x1B];
char audioOptionLabels[2][4],terrainDetailLabels[3][5];
uint8_t saveDiskFullText[0x2B],saveDiskErrorText[0x30],loadDiskErrorText[0x31];
MwSaveDiskPrompt saveDiskPrompt;
uint8_t newsAtStart,newsAtEnd;
uint16_t newsLastArticleId;
char newsBoundaryText[0x1B];
MwCampaignEvent **newsArticleCursor,**newsArticleListStart;
static MwUiRecord optionsRecords[CAMPAIGN_OPTIONS_ROWS],restoreRecords[CAMPAIGN_SAVE_ROWS+1];
static MwUiRecord confirmationRecords[2],newsRecords[CAMPAIGN_NEWS_ROWS];
/* 0960 probes base + 255 * 14 before rejecting an FF link. For the last
 * three menus in 1090 this reaches 1AA5 through the segment overlap. */
MwUiMenu optionsMenu = { optionsRecords, CAMPAIGN_OPTIONS_ROWS, &eventTextStorage[0x0A8D - EVENT_TEXT_STORAGE_START] };
MwUiMenu restoreMenu = { restoreRecords, CAMPAIGN_SAVE_ROWS + 1, &eventTextStorage[0x0C1D - EVENT_TEXT_STORAGE_START] };
MwUiMenu confirmationMenu = { confirmationRecords, 2, &eventTextStorage[0x09D6 - EVENT_TEXT_STORAGE_START] };
MwUiMenu newsMenu = { newsRecords, CAMPAIGN_NEWS_ROWS, (const uint8_t *)&repairSystemConditionRows[5].caption.text[24] };

void MwInitializeCampaignOptions(void)
{
    /* The bar's FF neighbour at 9E3E is the Quit row's right link. */
    barMenu.sentinelEnabled = &optionsRecords[OPTION_QUIT].rightRecordIndex;
    optionsMenuSelection = 0;
    saveFileHandle = saveFileCount = 0;
    saveSearchFilename = NULL;
    saveListWriteRow = NULL;
    memset(selectedSaveFilename, 0, sizeof(selectedSaveFilename));
    newsAtStart = newsAtEnd = 0;
    newsLastArticleId = 0;
    newsArticleCursor = newsArticleListStart = NULL;
    memcpy(newsBoundaryText, "NO OTHER MESSAGES ON FILE!", sizeof(newsBoundaryText));
    memcpy(saveFindPattern, "*.GAM", sizeof(saveFindPattern));
    memcpy(saveNamePrompt, "ENTER A NAME FOR THIS GAME", sizeof(saveNamePrompt));
    memcpy(saveDiskFullText, "THIS DISK IS FULL!\rTHE GAME WAS NOT SAVED.", sizeof(saveDiskFullText));
    memcpy(saveDiskErrorText,
        "THERE WAS A DISK ERROR!\rTHE GAME WAS NOT SAVED.", sizeof(saveDiskErrorText));
    memcpy(loadDiskErrorText,
        "THERE WAS A DISK ERROR!\rPLEASE CHECK YOUR DRIVE.", sizeof(loadDiskErrorText));
    saveDiskPrompt = (MwSaveDiskPrompt){ "PUT SAVE GAME DISK INTO\rDRIVE ", ' ', ":" };
    static const char audio[][4] = { "OFF", "ON " };
    memcpy(audioOptionLabels, audio, sizeof(audio));
    static const char detail[][5] = { "LOW ", "MED ", "HIGH" };
    memcpy(terrainDetailLabels, detail, sizeof(detail));

    /* 1090:9D52 */
    optionsPanel = (MwPanelDescriptor){ 90, 80, 140, 16, 7, 1, 8, 4 };
    optionsPanel.lines[0] = SetCaption(&optionsLabels[0], 26, 8, 3, " SAVE GAME");
    optionsPanel.lines[1] = SetCaption(&optionsLabels[1], 22, 20, 3, "RESTORE GAME");
    optionsPanel.lines[2] = SetCaption(&optionsLabels[2], 14, 30, 3, "TURN SOUND OFF");
    optionsPanel.lines[3] = SetCaption(&optionsLabels[3], 22, 40, 3, "DETAIL: LOW ");
    optionsPanel.lines[4] = SetCaption(&optionsLabels[4], 22, 50, 3, "RESTART GAME");
    optionsPanel.lines[5] = SetCaption(&optionsLabels[5], 26, 60, 3, "EXIT TO DOS");
    optionsPanel.lines[6] = SetCaption(&optionsLabels[6], 22, 70, 3, "  CONTINUE");

    /* 1090:9DEB */
    optionsMenu.records[0] = TextChoice(1, 116, 88, CAMPAIGN_CALLBACK_SAVE_CAMPAIGN,
        optionsPanel.lines[0], 6, 1, 0xFF, 0xFF);
    optionsMenu.records[1] = TextChoice(1, 112, 100, CAMPAIGN_CALLBACK_OPEN_LOAD_MENU,
        optionsPanel.lines[1], 0, 2, 0xFF, 0xFF);
    optionsMenu.records[2] = TextChoice(1, 104, 110, CAMPAIGN_CALLBACK_TOGGLE_AUDIO,
        optionsPanel.lines[2], 1, 3, 0xFF, 0xFF);
    optionsMenu.records[3] = TextChoice(1, 112, 120, CAMPAIGN_CALLBACK_CYCLE_TERRAIN_DETAIL,
        optionsPanel.lines[3], 2, 4, 0xFF, 0xFF);
    optionsMenu.records[4] = TextChoice(1, 112, 130, CAMPAIGN_CONTINUE_CONFIRM_RESTART,
        optionsPanel.lines[4], 3, 5, 0xFF, 0xFF);
    optionsMenu.records[5] = TextChoice(1, 116, 140, CAMPAIGN_CONTINUE_CONFIRM_QUIT,
        optionsPanel.lines[5], 4, 6, 0xFF, 0xFF);
    optionsMenu.records[6] = TextChoice(1, 112, 150, CAMPAIGN_CONTINUE_PLANET_HUB,
        optionsPanel.lines[6], 5, 0, 0xFF, 0xFF);

    /* 1090:9CBE */
    confirmationPanel = (MwPanelDescriptor){ 76, 100, 168, 26, 3, 4, 8, 4 };
    confirmationPanel.lines[0] = SetCaption(&confirmationLabels[0], 16, 8, 3,
        "ARE YOU SURE YOU \rWANT TO QUIT ?");
    confirmationPanel.lines[1] = SetCaption(&confirmationLabels[2], 72, 30, 3, "YES");
    confirmationPanel.lines[2] = SetCaption(&confirmationLabels[3], 76, 40, 3, "NO");
    SetCaption(&confirmationLabels[1], 16, 8, 3, "ARE YOU SURE YOU \rWANT TO RESTART ?");

    /* 1090:9D34 */
    confirmationMenu.records[0] = TextChoice(1, 148, 130, CAMPAIGN_CONTINUE_QUIT_FROM_OPTIONS,
        confirmationPanel.lines[1], 1, 1, 0xFF, 0xFF);
    confirmationMenu.records[1] = TextChoice(1, 152, 140, CAMPAIGN_CONTINUE_OPTIONS_REDRAW,
        confirmationPanel.lines[2], 0, 0, 0xFF, 0xFF);

    /* 1090:9E4D */
    restorePanel = (MwPanelDescriptor){ 52, 20, 216, 16, 14, 1, 8, 4 };
    restorePanel.lines[0] = SetCaption(&restoreHeading, 24, 8, 8, "SELECT A GAME TO LOAD");
    saveListRows[0] = (MwSaveListRow){
        { 60, 20, 3, saveListRows[0].caption.text }, .caption.text = " 1:         " };
    restorePanel.lines[1] = &saveListRows[0].display;
    saveListRows[1] = (MwSaveListRow){
        { 60, 30, 3, saveListRows[1].caption.text }, .caption.text = " 2:         " };
    restorePanel.lines[2] = &saveListRows[1].display;
    saveListRows[2] = (MwSaveListRow){
        { 60, 40, 3, saveListRows[2].caption.text }, .caption.text = " 3:         " };
    restorePanel.lines[3] = &saveListRows[2].display;
    saveListRows[3] = (MwSaveListRow){
        { 60, 50, 3, saveListRows[3].caption.text }, .caption.text = " 4:         " };
    restorePanel.lines[4] = &saveListRows[3].display;
    saveListRows[4] = (MwSaveListRow){
        { 60, 60, 3, saveListRows[4].caption.text }, .caption.text = " 5:         " };
    restorePanel.lines[5] = &saveListRows[4].display;
    saveListRows[5] = (MwSaveListRow){
        { 60, 70, 3, saveListRows[5].caption.text }, .caption.text = " 6:         " };
    restorePanel.lines[6] = &saveListRows[5].display;
    saveListRows[6] = (MwSaveListRow){
        { 60, 80, 3, saveListRows[6].caption.text }, .caption.text = " 7:         " };
    restorePanel.lines[7] = &saveListRows[6].display;
    saveListRows[7] = (MwSaveListRow){
        { 60, 90, 3, saveListRows[7].caption.text }, .caption.text = " 8:         " };
    restorePanel.lines[8] = &saveListRows[7].display;
    saveListRows[8] = (MwSaveListRow){
        { 60, 100, 3, saveListRows[8].caption.text }, .caption.text = " 9:         " };
    restorePanel.lines[9] = &saveListRows[8].display;
    saveListRows[9] = (MwSaveListRow){
        { 60, 110, 3, saveListRows[9].caption.text }, .caption.text = "10:         " };
    restorePanel.lines[10] = &saveListRows[9].display;
    saveListRows[10] = (MwSaveListRow){
        { 60, 120, 3, saveListRows[10].caption.text }, .caption.text = "11:         " };
    restorePanel.lines[11] = &saveListRows[10].display;
    saveListRows[11] = (MwSaveListRow){
        { 60, 130, 3, saveListRows[11].caption.text }, .caption.text = "12:         " };
    restorePanel.lines[12] = &saveListRows[11].display;
    restorePanel.lines[13] = SetCaption(&restoreCancel, 60, 140, 3, "   CANCEL");

    /* 1090:9F7B */
    for (unsigned i = 0; i < CAMPAIGN_SAVE_ROWS; ++i)
        restoreMenu.records[i] = TextChoice(1, 112, 40 + 10 * i, CAMPAIGN_CALLBACK_LOAD_SELECTED_CAMPAIGN,
            restorePanel.lines[i + 1], i ? i - 1 : CAMPAIGN_SAVE_ROWS, i + 1, 0xFF, 0xFF);
    restoreMenu.records[12] = TextChoice(1, 112, 160, CAMPAIGN_CONTINUE_OPTIONS,
        restorePanel.lines[13], 11, 0, 0xFF, 0xFF);

    /* 1090:2500 */
    newsMenuPanel = (MwPanelDescriptor){ 46, 185, 200, 0, 3, 0, 0, 1 };
    newsMenuPanel.lines[0] = SetCaption(&newsMenuLabels[0], 1, 0, 3, "PREVIOUS");
    newsMenuPanel.lines[1] = SetCaption(&newsMenuLabels[1], 97, 0, 3, "NEXT");
    newsMenuPanel.lines[2] = SetCaption(&newsMenuLabels[2], 175, 0, 3, "DONE");

    /* 1090:2538 */
    newsMenu.records[0] = TextChoice(1, 47, 185, CAMPAIGN_CONTINUE_PREVIOUS_NEWS_ARTICLE,
        newsMenuPanel.lines[0], 0xFF, 0xFF, 0xFF, 1);
    newsMenu.records[1] = TextChoice(1, 143, 185, CAMPAIGN_CONTINUE_NEXT_NEWS_ARTICLE,
        newsMenuPanel.lines[1], 0xFF, 0xFF, 0, 2);
    newsMenu.records[2] = TextChoice(1, 221, 185, CAMPAIGN_CONTINUE_COMPANY_MENU,
        newsMenuPanel.lines[2], 0xFF, 0xFF, 1, 0xFF);
}
