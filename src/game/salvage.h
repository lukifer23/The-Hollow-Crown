#pragma once
static inline bool isSalvage(int site) {
    return site >= FORGE_STRAP && site <= LOCK_BOX;
}
static inline bool hasBrace(const Save *p) {
    return p->recovered[FIND_KITE_BRACE] != 0;
}
bool validFinds(const Save *p);
bool findReady(const Save *p, int site);
bool findEmpty(const Save *p, int site);
void openFind(Game *g, int site);
