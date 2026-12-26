#pragma once

// One request inside an isolated --bench replay. The main thread owns
// the sink only while it calls finishSave. A second tick can have its
// own record before the same swap. Ordinary play supplies no clock.
enum SaveStage {
    READ_BANKS, ENCODE_BANK, CREATE_TEMP, WRITE_TEMP, SYNC_TEMP,
    CLOSE_TEMP, RENAME_BANK, SYNC_FOLDER, SAVE_STAGES
};
typedef struct {
    double (*now)(void);
    double last, elapsed[SAVE_STAGES];
    unsigned revision;
    int bytes, durable;
} SaveTimes;

void timeSave(SaveTimes *times);
