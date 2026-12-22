#ifndef MW_MAIN_1090_UI_H
#define MW_MAIN_1090_UI_H
#include "mechwarrior/campaign_continuations.h"
#include "mechwarrior/campaign_service.h"
#include <assert.h>
#include <string.h>

/* Each caption owns its writable string and ink. Panel and menu entries
 * must both see changes made by the callbacks. */
static inline MwPanelText *SetCaption(MwServiceCaption *row, uint16_t x, uint16_t y,
    uint8_t colour, const char *label)
{
    size_t bytes = strlen(label) + 1;
    assert(bytes <= sizeof(row->text));
    memcpy(row->text, label, bytes);
    row->display = (MwPanelText){ x, y, colour, row->text };
    return &row->display;
}

/* 081B:089B. The word at +8 is a colour pointer for text and a picture
 * number for graphics. Crew and map callbacks supply some captions later. */
static inline MwUiRecord TextChoice(uint8_t enabled, uint16_t x, uint16_t y,
    uint16_t callback, MwPanelText *line, uint8_t up, uint8_t down, uint8_t left, uint8_t right)
{
    return (MwUiRecord){ enabled, 1, x, y, callback, 0,
        line ? line->text : NULL, line ? &line->colour : NULL, up, down, left, right };
}

#endif
