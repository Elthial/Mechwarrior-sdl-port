#include "mechwarrior/port_diagnostics.h"
#include "mechwarrior/campaign_continuations.h"
#include "mechwarrior/campaign_events.h"
#include "mechwarrior/campaign_mechanics.h"
#include "mechwarrior/campaign_state.h"
#include "mechwarrior/campaign_economy.h"
#include "mechwarrior/ega_campaign.h"
#include <stdlib.h>

enum { EVENT_PAGE_PANEL_X=0x001D, EVENT_PAGE_PANEL_Y=0x0017,
    EVENT_PAGE_PANEL_WIDTH=0x0106, EVENT_PAGE_PANEL_HEIGHT=0x009A,
    EVENT_PAGE_TEXT_X=0x001F, EVENT_PAGE_TEXT_Y=0x0019 };

/* MW_MAIN081B:61CC..621E. FF asks0EF1 to skip THIS caller's return word:
 * the page remains visible and the actual text origin reaches the choice code.
 * Without FF,6210 overwrites AX with1AA5 before the next-page test. */
MwTextPanelReturn MwShowCampaignEventText(uint16_t textId)
{
    if (textId==8) textPanelYOverride=0x0082;
    if (textId>=EVENT_TEXT_DIRECTORY_COUNT || !eventTextRecords[textId]) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: textId>=EVENT_TEXT_DIRECTORY_COUNT || !eventTextRecords[textId]"); /* Unrepresented zero-directory alias, not a native empty-text test. */
    const uint8_t *page=eventTextRecords[textId];
    MwNativeByteView text={eventTextStorage,EVENT_TEXT_STORAGE_START,sizeof(eventTextStorage)};
    for (;;)
    {
        if (*page==EVENT_TEXT_PLACEHOLDER)
        {
            ++page;
            textPanelContinuationMode=TEXT_PANEL_MODE_DISCARD_RETURN;
        }
        const MwEventTextPageHeader *header=(const MwEventTextPageHeader *)page;
        eventTextRowCount=header->rowCount;
        page+=sizeof(*header);
        MwTextPanelReturn result=MwShowCompactTextPanel(0x000C,0x000A,0x002F,
            eventTextRowCount+3,&text,(uint16_t)(page-eventTextStorage+EVENT_TEXT_STORAGE_START));
        if (result.discardReturnWord) return result; /*100C RET bypasses6210..621E. */
        page=&eventTextStorage[result.textOffset-EVENT_TEXT_STORAGE_START+1];
        if (page>=eventTextStorage+sizeof(eventTextStorage)) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: page>=eventTextStorage+sizeof(eventTextStorage)");
        if (!*page)
        {
            result.textOffset=(uint16_t)(page-eventTextStorage+EVENT_TEXT_STORAGE_START);
            return result;
        }
    }
}

/* MW_MAIN081B:6855..6912. Native byte clear [0448,0B5D) expressed as
 * assignments to its nonoverlapping typed owners. IRQ/timer state is outside
 * this range and there are no intervening calls. Memory tier0B5D is retained. */
uint16_t MwRestartCampaignContinuation(void)
{
    if (!campaignStopMusic) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !campaignStopMusic");
    campaignStopMusic();
    campaignEventReturnContinuation=campaignEventDispatchReturnContinuation=0; /*6865/66 discard suspended native frames. */
    campaignRestartPending=0;
    for (uint16_t i=0;i<CAMPAIGN_NOTIFICATION_COUNT;++i) notificationPending[i]=0;
    MwResetCampaignCompany();
    return CAMPAIGN_CONTINUE_INITIALIZE_COMPANY; /* Native JMP into the same166D body, not a new procedure. */
}

/* MW_MAIN081B:6153..61BE. This style deliberately does not parse FF. Only
 * intermediate pages acknowledge input; the final page remains displayed. */
MwTextPanelReturn MwShowClassThreeEventPages(uint16_t textId)
{
    EgaSelectFont(0);
    EgaFillDisplayPageRectangle(EVENT_PAGE_PANEL_X,EVENT_PAGE_PANEL_Y,EVENT_PAGE_PANEL_WIDTH,EVENT_PAGE_PANEL_HEIGHT,Campaign_Pal_EGA_Black);
    if (textId>=EVENT_TEXT_DIRECTORY_COUNT || !eventTextRecords[textId]) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: textId>=EVENT_TEXT_DIRECTORY_COUNT || !eventTextRecords[textId]");
    const uint8_t *page=eventTextRecords[textId];
    MwNativeByteView text={eventTextStorage,EVENT_TEXT_STORAGE_START,sizeof(eventTextStorage)};
    for (;;)
    {
        page+=sizeof(MwEventTextPageHeader);
        uint16_t cursor=EgaDrawTextWithLineSpacing(EVENT_PAGE_TEXT_X,EVENT_PAGE_TEXT_Y,Campaign_Pal_EGA_Green,&text,(uint16_t)(page-eventTextStorage+EVENT_TEXT_STORAGE_START));
        page=&eventTextStorage[cursor-EVENT_TEXT_STORAGE_START+1];
        if (page>=eventTextStorage+sizeof(eventTextStorage)) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: page>=eventTextStorage+sizeof(eventTextStorage)");
        if (!*page)
        {
            MwTextPanelReturn result={(uint16_t)(page-eventTextStorage+EVENT_TEXT_STORAGE_START),0x1AA5,0,false};
            return result; /* Register projection; no class03 choice consumes BX. */
        }
        MwWaitForInputAcknowledgment();
        EgaFillDisplayPageRectangle(EVENT_PAGE_PANEL_X,EVENT_PAGE_PANEL_Y,EVENT_PAGE_PANEL_WIDTH,EVENT_PAGE_PANEL_HEIGHT,Campaign_Pal_EGA_Black);
    }
}

/* MW_MAIN081B:6668..66CB. No positive-selector alternative; the script BYTE
 * is complemented unconditionally. Text writes persist in the resource owner. */
void MwEventSubstitutePlanetName(const MwEventCommand *command)
{
    if (eventConditionResult==1)
    {
        uint16_t reference=(uint16_t)command->operand.planetSelector^UINT16_MAX;
        if (reference>=6 || currentEventId>=EVENT_TEXT_DIRECTORY_COUNT
            || !eventTextRecords[currentEventId]) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: reference>=6 || currentEventId>=EVENT_TEXT_DIRECTORY_COUNT || !eventTextRecords[currentEventId]");
        uint16_t planetIndex=campaignEventPlanetSelectors[reference]-1;
        if (planetIndex>=CAMPAIGN_PLANET_COUNT) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: planetIndex>=CAMPAIGN_PLANET_COUNT");
        uint16_t planetOffset=planetRecordOffsets[planetIndex];
        if (planetOffset<PLANET_RECORDS_START || planetOffset+PLANET_NAME_HEADER_BYTES>=PLANET_RECORDS_END) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: planetOffset<PLANET_RECORDS_START || planetOffset+PLANET_NAME_HEADER_BYTES>=PLANET_RECORDS_END");
        const uint8_t *planetName=&planetRecordStorage[planetOffset-PLANET_RECORDS_START+PLANET_NAME_HEADER_BYTES];
        uint8_t *write=eventTextRecords[currentEventId]+2;
        while (*write!=EVENT_TEXT_PLACEHOLDER)
        {
            if (++write==eventTextStorage+sizeof(eventTextStorage)) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: ++write==eventTextStorage+sizeof(eventTextStorage)");
        }
        ++write;
        uint16_t padding=EVENT_PLANET_NAME_FIELD_BYTES;
        while (*planetName)
        {
            if (write==eventTextStorage+sizeof(eventTextStorage)
                || planetName==planetRecordStorage+sizeof(planetRecordStorage)) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: write==eventTextStorage+sizeof(eventTextStorage) || planetName==planetRecordStorage+sizeof(planetRecordStorage)");
            *write++=*planetName++;
            --padding;
        }
        do /* Native LOOP executes even with CX0. No bounded-copy rewrite. */
        {
            if (write==eventTextStorage+sizeof(eventTextStorage)) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: write==eventTextStorage+sizeof(eventTextStorage)"); /* Unrepresented wrap into the encoded directory, not a native length clamp. */
            *write++=EVENT_TEXT_PLACEHOLDER;
        } while (--padding!=0);
    }
    eventOperandCursor=command->next;
}

/* MW_MAIN081B:66CC..67C4. Returned code offsets are nonlocal JMP transport,
 * not native AX results. The skipped interpreter call remains suspended. */
uint16_t MwEventOpenChoiceContinuation(const MwEventCommand *command)
{
    if (eventConditionResult!=1)
    {eventOperandCursor=command->next;return 0;}
    eventChoiceCount=command->operand.choices.count;
    MwUiRecord *records=eventChoiceCount==2?eventTwoChoiceRecords:eventThreeChoiceRecords;
    uint16_t choices=eventChoiceCount==2?2:3;
    for (uint16_t i=0;i<choices;++i)
    {
        MwEventCaption *caption=command->operand.choices.captions[i];
        if (!caption) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !caption");
        records[i].text=caption->text;
        records[i].textColour=&caption->colour;
    }
    for (uint16_t i=0;i<choices;++i) eventChoiceBranches[i]=command->operand.choices.branches[i];
    if (currentEventId!=EVENT_DARK_WING_BASE_ATTACK)
    {
        if (currentEventId>=CAMPAIGN_EVENT_SEEN_FLAGS) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: currentEventId>=CAMPAIGN_EVENT_SEEN_FLAGS");
        eventSeenFlags[currentEventId]=1;
    }
    if (campaignEventClass>=7 || !eventClassHandlers[campaignEventClass]) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: campaignEventClass>=7 || !eventClassHandlers[campaignEventClass]");
    MwTextPanelReturn display=eventClassHandlers[campaignEventClass](currentEventId);
    /* Place choices relative to the text panel on either return path. */
    uint16_t x=display.textOriginX+0x000C;
    for (uint16_t i=0;i<2;++i) eventTwoChoiceRecords[i].x=x;
    for (uint16_t i=0;i<3;++i) eventThreeChoiceRecords[i].x=x;
    uint16_t y=(uint8_t)(eventTextRowCount-eventChoiceCount)*EVENT_CHOICE_ROW_PIXELS+display.textOriginY;
    eventTwoChoiceRecords[0].y=eventThreeChoiceRecords[0].y=y;
    y+=EVENT_CHOICE_ROW_PIXELS;
    eventTwoChoiceRecords[1].y=eventThreeChoiceRecords[1].y=y;
    y+=EVENT_CHOICE_ROW_PIXELS;eventThreeChoiceRecords[2].y=y;
    eventChoiceSavedFontIndex=EgaGetFontIndex();
    EgaSelectFont(0);
    MwSelectUiRecordTable(0,eventChoiceCount==2?&eventTwoChoiceMenu:&eventThreeChoiceMenu);
    return CAMPAIGN_CONTINUE_UI;
}

/* MW_MAIN081B:67C5..67F7.67D8 remains a shared label, not a Support method. */
uint16_t MwEventFirstChoiceCallback(void)
{
    EgaSelectFont(eventChoiceSavedFontIndex);
    MwRestoreSavedTextPanelRegion();
    const MwCampaignEvent *branch=eventChoiceBranches[0];
    if (campaignRestartPending==1) return CAMPAIGN_CONTINUE_RESTART;
    if (currentEventId==EVENT_DARK_WING_BASE_ATTACK) return CAMPAIGN_CONTINUE_EVENT_COMBAT;
    if (!campaignEventReturnContinuation) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !campaignEventReturnContinuation"); /* Unrepresented caller frame, not an ordinary UI RET. */
    if (currentEventId==EVENT_CONTINUE_OR_QUIT) return campaignEventReturnContinuation;
    if (!branch) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !branch"); /* Encoded DS0000 branch is unrepresented, not success. */
    currentEventId=branch->eventId;
    bool carry;
    uint16_t transfer=MwInterpretCampaignEvent(branch,&carry);
    return transfer?transfer:campaignEventReturnContinuation;
}

/* MW_MAIN081B:67F8..6827. Restart quit is tested before panel close; the
 * shared67D8 comparisons are reread AFTER close for the ordinary branch. */
uint16_t MwEventSecondChoiceCallback(void)
{
    EgaSelectFont(eventChoiceSavedFontIndex);
    if (campaignRestartPending==1) return CAMPAIGN_CONTINUE_EVENT_QUIT;
    MwRestoreSavedTextPanelRegion();
    if (currentEventId==EVENT_DARK_WING_BASE_ATTACK) return CAMPAIGN_CONTINUE_EVENT_COMBAT_RETURN;
    if (currentEventId==EVENT_CONTINUE_OR_QUIT) return CAMPAIGN_CONTINUE_EVENT_QUIT;
    const MwCampaignEvent *branch=eventChoiceBranches[1];
    if (campaignRestartPending==1) return CAMPAIGN_CONTINUE_RESTART;
    if (currentEventId==EVENT_DARK_WING_BASE_ATTACK) return CAMPAIGN_CONTINUE_EVENT_COMBAT;
    if (!campaignEventReturnContinuation) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !campaignEventReturnContinuation");
    if (currentEventId==EVENT_CONTINUE_OR_QUIT) return campaignEventReturnContinuation;
    if (!branch) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !branch");
    currentEventId=branch->eventId;
    bool carry;
    uint16_t transfer=MwInterpretCampaignEvent(branch,&carry);
    return transfer?transfer:campaignEventReturnContinuation;
}

/* MW_MAIN081B:6828..683C, JMP67D8. No invented count guard: branch2 can be
 * stale after a two-choice dialog, just as the original stored WORD can. */
uint16_t MwEventThirdChoiceCallback(void)
{
    EgaSelectFont(eventChoiceSavedFontIndex);
    MwRestoreSavedTextPanelRegion();
    const MwCampaignEvent *branch=eventChoiceBranches[2];
    if (campaignRestartPending==1) return CAMPAIGN_CONTINUE_RESTART;
    if (currentEventId==EVENT_DARK_WING_BASE_ATTACK) return CAMPAIGN_CONTINUE_EVENT_COMBAT;
    if (!campaignEventReturnContinuation) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !campaignEventReturnContinuation");
    if (currentEventId==EVENT_CONTINUE_OR_QUIT) return campaignEventReturnContinuation;
    if (!branch) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !branch");
    currentEventId=branch->eventId;
    bool carry;
    uint16_t transfer=MwInterpretCampaignEvent(branch,&carry);
    return transfer?transfer:campaignEventReturnContinuation;
}

/* MW_MAIN081B:683D..6854; shared015F cleanup follows the explicit music stop. */
uint16_t MwQuitFromEventContinuation(void)
{
    if (!campaignStopMusic) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !campaignStopMusic");
    campaignStopMusic();
    launcherExitCode=CAMPAIGN_EXIT_QUIT;
    return CAMPAIGN_CONTINUE_CLEANUP;
}

/* MW_MAIN081B:6913..692A. INC BL wraps independently of the planet WORD. */
uint16_t MwPrepareEventSpecialCombatContinuation(void)
{
    combatPlanetSelector=(uint8_t)(currentPlanetIndex+1);
    deploymentLandscapeIndex=(uint8_t)currentPlanetLandscapeIndex;
    combatScenarioCode=COMBAT_SCENARIO_DARK_WING_BASE;
    return CAMPAIGN_CONTINUE_EVENT_DEPLOYMENT;
}
