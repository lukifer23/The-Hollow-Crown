#pragma once

// A stake buys one more run, one supplier and a larger workshop.
// Eligibility comes from real visits kept by the map.
enum { RUNS = 5, RESERVE_DAYS = 8 };
enum { ACCOUNTS, STOCKROOM, COACHES, DESK_TABS };
enum { BROWSING, BACK_RUN, HIRE_ROUND, BUY_GOODS, OUTBOUND, HOMEWARD, LOAD_MEAL, LOAD_TOOLS };
enum {
    EARLY_HOBB = 1 << 10,
    LATE_HOBB = 1 << 11,
    FIRST_WEIGHHOUSE = 1 << 12,
    FIRST_BARGE = 1 << 13,
    PENNY_REST = 1 << 14,
    PENNY_ROUND = 1 << 15, // She brings every jar to the wagon
    DISPATCH_MASK = (1 << 16) - 1
};
typedef struct {
    Cost cargo;
    int price;
} Request;
typedef struct {
    int cost, rate, key, destination, minutes;
    Point stop;
    Deal offer;
    Request request[2];
    const char *project, *road, *visit, *letter;
} Contract;
extern const Contract runs[RUNS];

enum { ROUND_PRICE = 400, ROUND_JARS = 2 }; // Paid once. With fewer jars than that it's quicker to walk
bool roundOffered(const Save *p);
int otherJars(const Save *p, int *coins);
bool validFreight(const Save *p);
int freightRate(const Save *p, int tier);
int tillLimit(const Save *p);
int spendToDate(int tier);
int delivered(const Save *p, int row);
int unitCost(const Save *p, int row);
bool openForBusiness(const Save *p, int row);
const char *freightProblem(const Game *g, int action);
void readFreight(Game *g);
int coachStop(int route);
bool lineVisited(const Save *p, int route);
int returnRun(const Save *p, int sign);
bool offerPassage(Game *g);
void openFreight(Game *g);
void freightInput(Game *g, unsigned hit);
void serveCustomers(Game *g, bool traveling);
const char *buyCargo(Save *p, int row);
