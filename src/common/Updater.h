#ifndef ABYSS_UPDATER_H
#define ABYSS_UPDATER_H

// Looks for a newer build on GitHub and installs it when asked to. Only builds that were made there have a number;
// others never look. It works in the background.
typedef enum UpdaterState {
    UPDATER_STATE_NONE, // Nothing new, or not known yet
    UPDATER_STATE_AVAILABLE,
    UPDATER_STATE_INSTALLING,
    UPDATER_STATE_READY, // The new build is there and has to be started
    UPDATER_STATE_FAILED
} UpdaterState;

void         Updater_Start(const char *directory); // For its temporary file
UpdaterState Updater_GetState(void);
int          Updater_GetBuild(void);    // The number of the new one
int          Updater_GetOwnBuild(void); // Of the running program, zero if it was not published
const char  *Updater_GetError(void);
void         Updater_Install(void);
void         Updater_Finish(char **arguments); // At the very end of the program, starts the new build if there is one

#endif // ABYSS_UPDATER_H
