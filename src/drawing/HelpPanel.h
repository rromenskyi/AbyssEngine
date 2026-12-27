#ifndef ABYSS_HELP_PANEL_H
#define ABYSS_HELP_PANEL_H

#include <stdbool.h>

// The list of the keys
typedef struct HelpPanel HelpPanel;

HelpPanel *HelpPanel_Create(void);
void       HelpPanel_Destroy(HelpPanel **panel);
void       HelpPanel_Update(HelpPanel *panel); // Opens or closes it when its key is pressed
bool       HelpPanel_Close(HelpPanel *panel);  // Returns false if it was not open. The panel may be NULL
void       HelpPanel_Draw(const HelpPanel *panel);

#endif // ABYSS_HELP_PANEL_H
