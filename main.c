#define _CRT_SECURE_NO_WARNINGS

#include <string.h>
#include <time.h>
#include <limits.h>
#include "smm_common.h"
#include "smm_object.h"
#include "smm_database.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH  "marbleFoodConfig.txt"
#define FESTFILEPATH  "marbleFestivalConfig.txt"

typedef struct {
    char name[MAX_CHARNAME];
    int position;
    long long energy;
    int credit;
    int isGraduate;
    int isExperiment;
    int expThreshold;
} smm_player_t;

static smm_player_t *player = NULL;
static int player_nr;
static int board_nr;
static int lab_pos = -1;
static int input_closed;
static int fatal_error;

/* Read a complete input line. */
static int readLine(char *buffer, int size)
{
    int c;

    if (fgets(buffer, size, stdin) == NULL) {
        input_closed = 1;
        return 0;
    }

    if (strchr(buffer, '\n') == NULL) {
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

/* Create one object and add it to the selected list. */
static int storeObject(
    int list,
    const char *name,
    int type,
    int credit,
    int energy,
    int grade)
{
    void *ptr = smmObj_genNodeGradeObj(
        name, type, credit, energy, grade
    );

    if (ptr == NULL)
        return 0;

    if (smmdb_addTail(list, ptr) != 0) {
        free(ptr);
        return 0;
    }

    return 1;
}

static void *getNode(int position)
{
    return smmdb_getData(LISTNO_NODE, position);
}

static int loadBoard(void)
{
    FILE *fp = fopen(BOARDFILEPATH, "r");
    char name[MAX_CHARNAME];
    int type, credit, energy;
    int result;
    int hasExperiment = 0;

    if (fp == NULL) {
        printf("Cannot open %s\n", BOARDFILEPATH);
        return 0;
    }

    while ((result = fscanf(fp, "%199s %d %d %d",
                            name, &type, &credit, &energy)) == 4) {
        int index = smmdb_len(LISTNO_NODE);

        if (type < 0 || type > 6 || credit < 0 || energy < 0) {
            fclose(fp);
            return 0;
        }

        if (!storeObject(
                LISTNO_NODE, name, type, credit, energy, -1)) {
            fclose(fp);
            return 0;
        }

        if (type == SMMNODE_TYPE_LABORATORY && lab_pos < 0)
            lab_pos = index;

        if (type == SMMNODE_TYPE_GOTOLAB)
            hasExperiment = 1;
    }

    if (result != EOF || ferror(fp)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);

    board_nr = smmdb_len(LISTNO_NODE);

    if (board_nr == 0)
        return 0;

    if (smmObj_getNodeGradeType(getNode(0)) !=
        SMMNODE_TYPE_HOME) {
        printf("The first board node must be Home.\n");
        return 0;
    }

    if (hasExperiment && lab_pos < 0) {
        printf("An experiment node requires a laboratory.\n");
        return 0;
    }

    return 1;
}

static int loadFood(void)
{
    FILE *fp = fopen(FOODFILEPATH, "r");
    char name[MAX_CHARNAME];
    int energy;
    int result;

    if (fp == NULL) {
        printf("Cannot open %s\n", FOODFILEPATH);
        return 0;
    }

    while ((result = fscanf(fp, "%199s %d", name, &energy)) == 2) {
        if (!storeObject(
                LISTNO_FOODCARD, name,
                SMMNODE_TYPE_FOODCHANCE, 0, energy, -1)) {
            fclose(fp);
            return 0;
        }
    }

    if (result != EOF || ferror(fp)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

static int loadFestival(void)
{
    FILE *fp = fopen(FESTFILEPATH, "r");
    char message[MAX_CHARNAME];

    if (fp == NULL) {
        printf("Cannot open %s\n", FESTFILEPATH);
        return 0;
    }

    while (fgets(message, sizeof(message), fp) != NULL) {
        if (strchr(message, '\n') == NULL && !feof(fp)) {
            printf("Festival message is too long.\n");
            fclose(fp);
            return 0;
        }

        message[strcspn(message, "\r\n")] = '\0';

        if (message[0] == '\0')
            continue;

        if (!storeObject(
                LISTNO_FESTCARD, message,
                SMMNODE_TYPE_FESTIVAL, 0, 0, -1)) {
            fclose(fp);
            return 0;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

static int generatePlayers(void)
{
    char line[256];
    char extra;
    int i;
    int initEnergy = smmObj_getNodeGradeEnergy(getNode(0));

    while (1) {
        printf("Number of players (1-%d): ", MAX_PLAYER);
        fflush(stdout);

        if (!readLine(line, sizeof(line)))
            return 0;

        if (sscanf(line, "%d %c", &player_nr, &extra) == 1 &&
            player_nr >= 1 && player_nr <= MAX_PLAYER)
            break;

        printf("Enter a valid player count.\n");
    }

    player = calloc((size_t)player_nr, sizeof(*player));

    if (player == NULL) {
        printf("Could not allocate players.\n");
        fatal_error = 1;
        return 0;
    }

    for (i = 0; i < player_nr; i++) {
        do {
            printf("Player %d name: ", i + 1);
            fflush(stdout);

            if (!readLine(player[i].name,
                          sizeof(player[i].name)))
                return 0;

        } while (player[i].name[0] == '\0');

        player[i].energy = initEnergy;
    }

    return 1;
}

static void printPlayerStatus(void)
{
    int i;

    printf("\n========== PLAYER STATUS ==========\n");

    for (i = 0; i < player_nr; i++) {
        void *ptr = getNode(player[i].position);

        printf("%s | position=%d (%s), credits=%d, "
               "energy=%lld, experiment=%s",
               player[i].name,
               player[i].position,
               smmObj_getNodeGradeName(ptr),
               player[i].credit,
               player[i].energy,
               player[i].isExperiment ? "Yes" : "No");

        if (player[i].isExperiment)
            printf(" (need %d or higher)",
                   player[i].expThreshold);

        printf("\n");
    }
}

static void *findGrade(int player_no, const char *name)
{
    int i;
    int list = LISTNO_OFFSET_GRADE + player_no;

    for (i = 0; i < smmdb_len(list); i++) {
        void *ptr = smmdb_getData(list, i);

        if (strcmp(smmObj_getNodeGradeName(ptr), name) == 0)
            return ptr;
    }

    return NULL;
}

static void printGrades(int player_no)
{
    int i;
    int list = LISTNO_OFFSET_GRADE + player_no;

    printf("\n--- Grades: %s ---\n", player[player_no].name);

    if (smmdb_len(list) == 0)
        printf("No lectures taken yet.\n");

    for (i = 0; i < smmdb_len(list); i++) {
        void *ptr = smmdb_getData(list, i);

        printf("%s | credits=%d, grade=%s\n",
               smmObj_getNodeGradeName(ptr),
               smmObj_getNodeGradeCredit(ptr),
               smmObj_getGradeName(
                   smmObj_getNodeGradeGrade(ptr)));
    }

    printf("Total credits: %d\n", player[player_no].credit);
}

static void takeLecture(int player_no, void *node)
{
    smm_player_t *p = &player[player_no];
    const char *name = smmObj_getNodeGradeName(node);
    int credit = smmObj_getNodeGradeCredit(node);
    int energy = smmObj_getNodeGradeEnergy(node);
    int grade;
    char line[256];

    if (findGrade(player_no, name) != NULL) {
        printf("Already taken. No duplicate enrollment.\n");
        return;
    }

    if (p->energy < energy) {
        printf("Not enough energy to take this lecture.\n");
        return;
    }

    while (1) {
        printf("Take %s? credits=%d, energy cost=%d (y/n): ",
               name, credit, energy);
        fflush(stdout);

        if (!readLine(line, sizeof(line)))
            return;

        if (strcmp(line, "n") == 0 ||
            strcmp(line, "N") == 0) {
            printf("Lecture dropped.\n");
            return;
        }

        if (strcmp(line, "y") == 0 ||
            strcmp(line, "Y") == 0)
            break;

        printf("Enter y or n.\n");
    }

    if (p->credit > INT_MAX - credit) {
        printf("Credit total is too large.\n");
        fatal_error = 1;
        return;
    }

    grade = rand() % MAX_GRADE;

    if (!storeObject(
            LISTNO_OFFSET_GRADE + player_no,
            name, SMMNODE_TYPE_LECTURE,
            credit, energy, grade)) {
        printf("Could not store grade.\n");
        fatal_error = 1;
        return;
    }

    p->credit += credit;
    p->energy -= energy;

    printf("Lecture completed: grade=%s, credits +%d, energy -%d\n",
           smmObj_getGradeName(grade), credit, energy);
}

/* Return immediately when a qualified player reaches Home. */
static void goForward(int player_no, int step)
{
    int i;
    smm_player_t *p = &player[player_no];

    printf("Route:");

    for (i = 0; i < step; i++) {
        void *node;

        p->position = (p->position + 1) % board_nr;
        node = getNode(p->position);

        printf(" -> %s", smmObj_getNodeGradeName(node));

        if (smmObj_getNodeGradeType(node) ==
            SMMNODE_TYPE_HOME) {
            int energy = smmObj_getNodeGradeEnergy(node);

            p->energy += energy;
            printf(" (energy +%d)", energy);

            if (p->credit >= GRADUATE_CREDIT) {
                p->isGraduate = 1;
                printf("\n");
                return;
            }
        }
    }

    printf("\n");
}

static void actionNode(int player_no)
{
    smm_player_t *p = &player[player_no];
    void *node = getNode(p->position);
    int type = smmObj_getNodeGradeType(node);

    printf("Landed on [%d] %s (%s)\n",
           p->position,
           smmObj_getNodeGradeName(node),
           smmObj_getNodeName(type));

    switch (type) {
    case SMMNODE_TYPE_LECTURE:
        takeLecture(player_no, node);
        break;

    case SMMNODE_TYPE_RESTAURANT:
    {
        int energy = smmObj_getNodeGradeEnergy(node);

        p->energy += energy;
        printf("Restaurant: energy +%d\n", energy);
        break;
    }

    case SMMNODE_TYPE_LABORATORY:
        printf("Visiting the laboratory. No experiment started.\n");
        break;

    case SMMNODE_TYPE_HOME:
        /* Home energy was added during movement. */
        break;

    case SMMNODE_TYPE_GOTOLAB:
        p->isExperiment = 1;
        p->expThreshold = rand() % MAX_DIE + 1;
        p->position = lab_pos;

        printf("Moved to laboratory [%d] %s.\n",
               lab_pos,
               smmObj_getNodeGradeName(getNode(lab_pos)));

        printf("Experiment starts on your next turn. "
               "Success requires %d or higher.\n",
               p->expThreshold);
        break;

    case SMMNODE_TYPE_FOODCHANCE:
    {
        int count = smmdb_len(LISTNO_FOODCARD);

        if (count > 0) {
            void *card = smmdb_getData(
                LISTNO_FOODCARD, rand() % count
            );

            int energy = smmObj_getNodeGradeEnergy(card);

            p->energy += energy;

            printf("Food card: %s, energy %+d\n",
                   smmObj_getNodeGradeName(card), energy);
        }
        else {
            printf("No food cards available.\n");
        }

        break;
    }

    case SMMNODE_TYPE_FESTIVAL:
    {
        int count = smmdb_len(LISTNO_FESTCARD);

        if (count > 0) {
            void *card = smmdb_getData(
                LISTNO_FESTCARD, rand() % count
            );

            printf("Festival mission: %s\n",
                   smmObj_getNodeGradeName(card));
        }
        else {
            printf("No festival cards available.\n");
        }

        break;
    }
    }
}

static void attemptExperiment(int player_no, int die)
{
    smm_player_t *p = &player[player_no];
    void *lab = getNode(p->position);
    int energy = smmObj_getNodeGradeEnergy(lab);

    p->energy -= energy;

    printf("Experiment: rolled=%d, required=%d, energy -%d\n",
           die, p->expThreshold, energy);

    if (die >= p->expThreshold) {
        p->isExperiment = 0;
        printf("Experiment succeeded. Move from your next turn.\n");
    }
    else {
        printf("Experiment failed. Stay in the laboratory.\n");
    }
}

/*
 * Free object payloads through the public database API.
 * The unchanged database module keeps its internal list nodes;
 * those are reclaimed by the operating system on process exit.
 */
static void cleanup(void)
{
    int list;
    int i;

    for (list = 0;
         list < LISTNO_OFFSET_GRADE + MAX_PLAYER;
         list++) {
        int count = smmdb_len(list);

        for (i = 0; i < count; i++) {
            void *ptr = smmdb_getData(list, i);
            free(ptr);
        }
    }

    free(player);
    player = NULL;
}

int main(void)
{
    char line[256];
    int turn = 0;
    int winner = -1;
    int i;

    if (!loadBoard() || !loadFood() || !loadFestival()) {
        printf("Configuration loading failed.\n");
        cleanup();
        return 1;
    }

    printf("Loaded: board=%d, food=%d, festival=%d\n",
           board_nr,
           smmdb_len(LISTNO_FOODCARD),
           smmdb_len(LISTNO_FESTCARD));

    for (i = 0; i < board_nr; i++) {
        void *node = getNode(i);

        printf("[%d] %s | %s, credit=%d, energy=%d\n",
               i,
               smmObj_getNodeGradeName(node),
               smmObj_getNodeName(
                   smmObj_getNodeGradeType(node)),
               smmObj_getNodeGradeCredit(node),
               smmObj_getNodeGradeEnergy(node));
    }

    if (!generatePlayers()) {
        cleanup();
        return fatal_error ? 1 : 0;
    }

    srand((unsigned int)time(NULL));

    while (!input_closed && !fatal_error) {
        int die;

        printPlayerStatus();

        printf("\n%s: Enter=roll, g=grades, q=quit: ",
               player[turn].name);
        fflush(stdout);

        if (!readLine(line, sizeof(line)))
            break;

        if (strcmp(line, "q") == 0 ||
            strcmp(line, "Q") == 0)
            break;

        if (strcmp(line, "g") == 0 ||
            strcmp(line, "G") == 0) {
            printGrades(turn);
            continue;
        }

        if (line[0] != '\0') {
            printf("Use Enter, g, or q.\n");
            continue;
        }

        die = rand() % MAX_DIE + 1;
        printf("Die: %d\n", die);

        if (player[turn].isExperiment) {
            attemptExperiment(turn, die);
        }
        else {
            goForward(turn, die);

            if (player[turn].isGraduate) {
                winner = turn;
                break;
            }

            actionNode(turn);
        }

        if (input_closed || fatal_error)
            break;

        turn = (turn + 1) % player_nr;
    }

    printPlayerStatus();

    if (winner >= 0) {
        printf("\n%s has graduated and wins!\n",
               player[winner].name);
        printGrades(winner);
    }
    else {
        printf("\nGame stopped.\n");
    }

    cleanup();
    return fatal_error ? 1 : 0;
}