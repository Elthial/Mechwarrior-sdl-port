#include "mechwarrior/campaign_events.h"
#include "mechwarrior/campaign_continuations.h"
#include <assert.h>
#include <string.h>

/* 1090:5CF4. Keep both FORGET IT captions. Their ink bytes are independent. */
static const MwEventCaption captions[] = {
    { 3, "FIGHT" },
    { 3, "RUN" },
    { 3, "FOLLOW ADDRESS" },
    { 3, "FORGET IT" },
    { 3, "HIDE" },
    { 3, "TALK" },
    { 3, "ACCEPT HER STORY" },
    { 3, "CHALLENGE HER STORY" },
    { 3, "FOLLOW HER" },
    { 3, "STAY DOWN" },
    { 3, "TRUST TASHA" },
    { 3, "TRUST KEARNEY" },
    { 3, "YES" },
    { 3, "NO" },
    { 3, "PLAY AGAIN" },
    { 3, "QUIT" },
    { 3, "GO ON" },
    { 3, "NOT INTERESTED" },
    { 3, "DEAL" },
    { 3, "NO DEAL" },
    { 3, "FORGET IT" },
    { 3, "WAIT" },
    { 3, "STRIKE NOW" },
    { 3, "ACCEPT HIS OFFER" },
    { 3, "PULL THE TRIGGER" },
    { 3, "DELAY" },
    { 3, "ATTACK" },
    { 3, "CONTINUE" },
};
_Static_assert(sizeof(captions) / sizeof(captions[0]) == CAMPAIGN_EVENT_CAPTION_COUNT, "Event captions");

/* 1090:6121. Physical record order matters for choice targets. A text ID
 * can have several scripts. 081B:639B alternates the 5E78 condition and
 * 5E8C action tables. Opcode 9 reaches 66CC in either position. */
enum { MAX_STORY_COMMANDS = 5 };
static const struct
{
    uint8_t textId, classCode, commandCount;
    MwEventCommand commands[MAX_STORY_COMMANDS];
} events[] = {
    /* 6121, record 0 */
    { 6, 2, 2, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -1 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-5 },
    } },
    /* 612B, record 1 */
    { 7, 4, 4, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 6 },
        { EVENT_ACTION_USE_OR },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 10 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-10 },
    } },
    /* 6138, record 2 */
    { 8, 5, 1, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 6 },
    } },
    /* 613D, record 3 */
    { 10, 2, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 6 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-5 },
    } },
    /* 6147, record 4 */
    { 11, 2, 2, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 30 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-15 },
    } },
    /* 6151, record 5 */
    { 12, 1, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 11 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -2 },
    } },
    /* 6158, record 6 */
    { 100, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -2 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 12 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[12], &eventChoiceCaptions[13] },
            { &campaignEventRecords[7], &campaignEventRecords[8] } } },
    } },
    /* 616A, record 7 */
    { 14, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 100 },
    } },
    /* 616F, record 8 */
    { 15, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 100 },
    } },
    /* 6174, record 9 */
    { 116, 0, 1, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -1 },
    } },
    /* 6179, record 10 */
    { 117, 0, 3, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 127 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 6189, record 11 */
    { 23, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 48 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 14 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[0], &eventChoiceCaptions[1] },
            { &campaignEventRecords[12], &campaignEventRecords[13] } } },
    } },
    /* 619B, record 12 */
    { 24, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 23 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[0], &eventChoiceCaptions[1] },
            { &campaignEventRecords[14], &campaignEventRecords[15] } } },
    } },
    /* 61AA, record 13 */
    { 25, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 23 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[0], &eventChoiceCaptions[1] },
            { &campaignEventRecords[14], &campaignEventRecords[16] } } },
    } },
    /* 61B9, record 14 */
    { 26, 0, 5, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 24 },
        { EVENT_ACTION_USE_OR },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 25 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 61CC, record 15 */
    { 27, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 24 },
    } },
    /* 61D1, record 16 */
    { 28, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 25 },
    } },
    /* 61D6, record 17 */
    { 36, 2, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 48 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 23 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-25 },
    } },
    /* 61E3, record 18 */
    { 37, 2, 4, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 36 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = (uint32_t)-75 },
        { EVENT_CONDITION_UNCHANGED },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -3 },
    } },
    /* 61F0, record 19 */
    { 38, 4, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -3 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 37 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -4 },
    } },
    /* 61FA, record 20 */
    { 39, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -3 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 38 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[0], &eventChoiceCaptions[1] },
            { &campaignEventRecords[21], &campaignEventRecords[22] } } },
    } },
    /* 620C, record 21 */
    { 40, 0, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 39 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 621C, record 22 */
    { 41, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 39 },
    } },
    /* 6221, record 23 */
    { 43, 3, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 41 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -3 },
    } },
    /* 6228, record 24 */
    { 45, 2, 3, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -4 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 38 },
    } },
    /* 6230, record 25 */
    { 45, 2, 3, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -4 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 58 },
    } },
    /* 6238, record 26 */
    { 46, 2, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 45 },
    } },
    /* 623D, record 27 */
    { 47, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 46 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[2], &eventChoiceCaptions[3] },
            { &campaignEventRecords[28], &campaignEventRecords[29] } } },
    } },
    /* 624C, record 28 */
    { 48, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 47 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 3,
            { &eventChoiceCaptions[4], &eventChoiceCaptions[0], &eventChoiceCaptions[5] },
            { &campaignEventRecords[30], &campaignEventRecords[31], &campaignEventRecords[32] } } },
    } },
    /* 625F, record 29 */
    { 49, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 47 },
    } },
    /* 6264, record 30 */
    { 50, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 48 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[0], &eventChoiceCaptions[1] },
            { &campaignEventRecords[31], &campaignEventRecords[33] } } },
    } },
    /* 6273, record 31 */
    { 51, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 48 },
    } },
    /* 6278, record 32 */
    { 52, 0, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 48 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 6288, record 33 */
    { 53, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 50 },
    } },
    /* 628D, record 34 */
    { 58, 3, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 46 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -4 },
    } },
    /* 6294, record 35 */
    { 54, 3, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 46 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -5 },
    } },
    /* 629B, record 36 */
    { 55, 1, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -5 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 54 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[6], &eventChoiceCaptions[7] },
            { &campaignEventRecords[38], &campaignEventRecords[37] } } },
    } },
    /* 62AD, record 37 */
    { 56, 1, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 55 },
    } },
    /* 62B2, record 38 */
    { 57, 1, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 55 },
    } },
    /* 62B7, record 39 */
    { 59, 3, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 55 },
    } },
    /* 62BC, record 40 */
    { 60, 3, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 56 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 59 },
    } },
    /* 62C4, record 41 */
    { 62, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 64 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[10], &eventChoiceCaptions[11] },
            { &campaignEventRecords[45], &campaignEventRecords[46] } } },
    } },
    /* 62D3, record 42 */
    { 63, 0, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 64 },
        { EVENT_ACTION_USE_OR },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 64 },
    } },
    /* 62DB, record 43 */
    { 64, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 25 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 57 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[8], &eventChoiceCaptions[9] },
            { &campaignEventRecords[41], &campaignEventRecords[42] } } },
    } },
    /* 62ED, record 44 */
    { 64, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = 25 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 59 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[8], &eventChoiceCaptions[9] },
            { &campaignEventRecords[41], &campaignEventRecords[42] } } },
    } },
    /* 62FF, record 45 */
    { 67, 0, 4, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 62 },
        { EVENT_ACTION_SUBSTITUTE_PLANET, .operand.planetSelector = -6 },
        { EVENT_CONDITION_UNCHANGED },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = 5000000 },
    } },
    /* 630C, record 46 */
    { 68, 0, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 62 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 631C, record 47 */
    { 0, 6, 3, {
        { EVENT_CONDITION_PLAYER_COMBAT_LOSS },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 632B, record 48 */
    { 114, 0, 5, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -6 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 67 },
        { EVENT_ACTION_DATE_WINDOW, .operand.dateWindow = { { 1, 1, 24 }, { 3, 19, 29 } } },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[26], &eventChoiceCaptions[25] },
            { NULL, NULL } } },
    } },
    /* 6344, record 49 */
    { 115, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -6 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 67 },
        { EVENT_ACTION_DATE_WINDOW, .operand.dateWindow = { { 3, 20, 29 }, { 12, 31, 99 } } },
    } },
    /* 6353, record 50 */
    { 118, 6, 2, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -6 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[27], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 6362, record 51 */
    { 69, 0, 4, {
        { EVENT_CONDITION_CURRENT_PLANET, .operand.planetSelector = -2 },
        { EVENT_ACTION_USE_AND },
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 23 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[16], &eventChoiceCaptions[17] },
            { &campaignEventRecords[52], &campaignEventRecords[53] } } },
    } },
    /* 6374, record 52 */
    { 70, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 69 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[18], &eventChoiceCaptions[19] },
            { &campaignEventRecords[54], &campaignEventRecords[53] } } },
    } },
    /* 6383, record 53 */
    { 71, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 69 },
    } },
    /* 6388, record 54 */
    { 72, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 70 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[20], &eventChoiceCaptions[21] },
            { &campaignEventRecords[55], &campaignEventRecords[56] } } },
    } },
    /* 6397, record 55 */
    { 73, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 72 },
    } },
    /* 639C, record 56 */
    { 74, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 72 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[22], &eventChoiceCaptions[21] },
            { &campaignEventRecords[57], &campaignEventRecords[58] } } },
    } },
    /* 63AB, record 57 */
    { 75, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 74 },
        { EVENT_ACTION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[23], &eventChoiceCaptions[24] },
            { &campaignEventRecords[59], &campaignEventRecords[60] } } },
    } },
    /* 63BA, record 58 */
    { 76, 0, 1, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 74 },
    } },
    /* 63BF, record 59 */
    { 77, 0, 3, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 75 },
        { EVENT_ACTION_QUEUE_RESTART },
        { EVENT_CONDITION_CHOICES, .operand.choices = { 2,
            { &eventChoiceCaptions[14], &eventChoiceCaptions[15] },
            { NULL, NULL } } },
    } },
    /* 63CF, record 60 */
    { 78, 0, 2, {
        { EVENT_CONDITION_SEEN_EVENT, .operand.seenEventId = 75 },
        { EVENT_ACTION_ADJUST_FUNDS, .operand.cashDelta = 200000 },
    } },
    /* 63D9, record 61 */
    { 79, 0, 1, {
        { EVENT_CONDITION_HOUSE_STANDING, .operand.houseStanding = { 1, -2 } },
    } },
    /* 63DF, record 62 */
    { 80, 0, 1, {
        { EVENT_CONDITION_HOUSE_STANDING, .operand.houseStanding = { 3, -2 } },
    } },
    /* 63E5, record 63 */
    { 81, 0, 1, {
        { EVENT_CONDITION_HOUSE_STANDING, .operand.houseStanding = { 4, -2 } },
    } },
    /* 63EB, record 64 */
    { 82, 0, 1, {
        { EVENT_CONDITION_HOUSE_STANDING, .operand.houseStanding = { 5, -2 } },
    } },
    /* 63F1, record 65 */
    { 83, 0, 1, {
        { EVENT_CONDITION_HOUSE_STANDING, .operand.houseStanding = { 2, -2 } },
    } },
};

/* 63F7. News entries use a single date condition. The same text can run
 * on several dates. Month and day are one-based, year is relative to 3000. */
static const struct
{
    uint8_t textId;
    MwEventDate date;
} articles[] = {
    { 1, { 4, 1, 24 } },
    { 2, { 4, 8, 24 } },
    { 5, { 4, 15, 24 } },
    { 4, { 5, 1, 24 } },
    { 44, { 6, 30, 24 } },
    { 29, { 7, 1, 24 } },
    { 42, { 8, 25, 24 } },
    { 16, { 11, 15, 24 } },
    { 3, { 4, 8, 25 } },
    { 3, { 4, 8, 26 } },
    { 22, { 6, 1, 26 } },
    { 30, { 8, 15, 26 } },
    { 31, { 9, 5, 26 } },
    { 32, { 11, 30, 26 } },
    { 20, { 3, 15, 27 } },
    { 33, { 7, 15, 27 } },
    { 34, { 8, 17, 27 } },
    { 35, { 11, 15, 27 } },
    { 3, { 4, 8, 27 } },
    { 21, { 5, 15, 27 } },
    { 17, { 1, 2, 28 } },
    { 18, { 1, 3, 28 } },
    { 19, { 1, 14, 28 } },
    { 3, { 4, 8, 28 } },
    { 3, { 4, 8, 29 } },
    { 85, { 1, 22, 25 } },
    { 86, { 11, 5, 24 } },
    { 87, { 3, 5, 25 } },
    { 88, { 4, 10, 25 } },
    { 89, { 9, 15, 25 } },
    { 90, { 2, 14, 25 } },
    { 92, { 8, 28, 26 } },
    { 93, { 1, 12, 28 } },
    { 94, { 28, 1, 27 } },
    { 95, { 10, 2, 27 } },
    { 96, { 31, 3, 27 } },
    { 97, { 30, 4, 27 } },
    { 98, { 6, 8, 27 } },
    { 99, { 10, 31, 27 } },
    { 112, { 11, 28, 27 } },
    { 101, { 6, 30, 28 } },
    { 102, { 8, 13, 28 } },
    { 103, { 8, 22, 28 } },
    { 104, { 8, 30, 28 } },
    { 105, { 10, 11, 28 } },
    { 106, { 10, 28, 28 } },
    { 107, { 11, 23, 28 } },
    { 108, { 1, 15, 29 } },
    { 109, { 4, 15, 29 } },
    { 110, { 4, 30, 29 } },
    { 111, { 5, 15, 29 } },
};

enum { STORY_COUNT = sizeof(events) / sizeof(events[0]),
    ARTICLE_COUNT = sizeof(articles) / sizeof(articles[0]) };
_Static_assert(STORY_COUNT + ARTICLE_COUNT == CAMPAIGN_EVENT_RECORD_COUNT, "Event records");

static void InitializeEventLists(void)
{
    /* 6073. The first 35 slots select story records in dispatch order.
     * News follows contiguously. Choice-only records do not appear here. */
    static const uint8_t order[] = {
        3, 0, 1, 2, 4, 5, 6, 9, 10, 11, 18, 17,
        19, 20, 23, 24, 25, 26, 27, 34, 35, 36, 39, 40,
        43, 44, 47, 48, 49, 51, 61, 62, 63, 64, 65
    };
    _Static_assert(sizeof(order) + ARTICLE_COUNT + 1 == CAMPAIGN_EVENT_LIST_ENTRIES, "List terminator");
    for (unsigned i = 0; i < sizeof(order); ++i)
        eventListEntries[i] = &campaignEventRecords[order[i]];
    for (unsigned i = 0; i < ARTICLE_COUNT; ++i)
        eventListEntries[sizeof(order) + i] = &campaignEventRecords[STORY_COUNT + i];
    eventListEntries[CAMPAIGN_EVENT_LIST_ENTRIES - 1] = NULL;

    /* 6067 selects suffixes of the same list, all ending at 611F. */
    eventLists[0] = NULL;
    eventLists[1] = &eventListEntries[0];
    eventLists[2] = &eventListEntries[9];
    eventLists[3] = &eventListEntries[12];
    eventLists[4] = &eventListEntries[13];
    eventLists[5] = &eventListEntries[21];
    fixedCampaignEvent = &campaignEventRecords[50]; /* 6293 selects 6353 directly. */
}

static void InitializeEventChoices(void)
{
    /* 5E1C and 5E38. 66CC replaces the active rows and branch pointers
     * before opening a choice. The other menu keeps its old captions. */
    memcpy(eventChoiceCaptions, captions, sizeof(captions));
    eventTwoChoiceRecords[0] = (MwUiRecord){ 1, 1, 100, 10, CAMPAIGN_CALLBACK_EVENT_FIRST_CHOICE,
        0, eventChoiceCaptions[0].text, &eventChoiceCaptions[0].colour, 1, 1, 0xFF, 0xFF };
    eventTwoChoiceRecords[1] = (MwUiRecord){ 1, 1, 100, 17, CAMPAIGN_CALLBACK_EVENT_SECOND_CHOICE,
        0, eventChoiceCaptions[1].text, &eventChoiceCaptions[1].colour, 0, 0, 0xFF, 0xFF };
    eventThreeChoiceRecords[0] = (MwUiRecord){ 1, 1, 0, 0, CAMPAIGN_CALLBACK_EVENT_FIRST_CHOICE,
        0, NULL, NULL, 2, 1, 0xFF, 0xFF };
    eventThreeChoiceRecords[1] = (MwUiRecord){ 1, 1, 0, 0, CAMPAIGN_CALLBACK_EVENT_SECOND_CHOICE,
        0, NULL, NULL, 0, 2, 0xFF, 0xFF };
    eventThreeChoiceRecords[2] = (MwUiRecord){ 1, 1, 0, 0, CAMPAIGN_CALLBACK_EVENT_THIRD_CHOICE,
        0, NULL, NULL, 1, 0, 0xFF, 0xFF };
    for (unsigned i = 0; i < 3; ++i) eventChoiceBranches[i] = NULL;
    eventChoiceCount = eventTextRowCount = 0;
    eventChoiceSavedFontIndex = 0;
}

void MwInitializeCampaignEvents(void)
{
    unsigned cursor = 0;
    for (unsigned i = 0; i < STORY_COUNT; ++i)
    {
        unsigned count = events[i].commandCount;
        assert(count && count <= MAX_STORY_COMMANDS && cursor + count <= CAMPAIGN_EVENT_COMMAND_COUNT);
        MwEventCommand *script = &campaignEventCommands[cursor];
        campaignEventRecords[i] = (MwCampaignEvent){ events[i].textId, events[i].classCode, script };
        for (unsigned j = 0; j < count; ++j)
        {
            script[j] = events[i].commands[j];
            if (j + 1 < count) script[j].next = &script[j + 1];
        }
        cursor += count;
    }
    assert(cursor + ARTICLE_COUNT == CAMPAIGN_EVENT_COMMAND_COUNT);
    for (unsigned i = 0; i < ARTICLE_COUNT; ++i)
    {
        MwEventCommand *script = &campaignEventCommands[cursor++];
        *script = (MwEventCommand){ EVENT_CONDITION_SCHEDULED_DATE, .operand.date = articles[i].date };
        campaignEventRecords[STORY_COUNT + i] = (MwCampaignEvent){
            articles[i].textId, EVENT_CLASS_REPEATABLE, script };
    }
    InitializeEventLists();
    InitializeEventChoices();
    for (unsigned i = 0; i < 7; ++i)
        eventClassHandlers[i] = i == EVENT_CLASS_REPEATABLE ? MwShowClassThreeEventPages : MwShowCampaignEventText;
    campaignEventChoice = MwEventOpenChoiceContinuation;
    campaignEventPlanetSubstitution = MwEventSubstitutePlanetName;
    /* A fresh child cannot resume a choice on the previous child's stack. */
    campaignEventReturnContinuation = campaignEventDispatchReturnContinuation = 0;
    eventOperandCursor = NULL;
    campaignEventClass = currentEventId = dispatchedEventCount = 0;
    eventConditionResult = eventCombineWithAnd = 0;
    eventScheduledMonthScratch = eventExpirySubmonthScratch = eventScheduledYearScratch = 0;
    planetArrivalEventsPending = campaignRestartPending = 0;
}
