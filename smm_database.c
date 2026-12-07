#include "smm_common.h"
#include "smm_database.h"

#define LIST_END -1
#define MAX_LIST LISTNO_OFFSET_GRADE + MAX_PLAYER

typedef struct node {
    int index;
    void *obj;
    void *next;
    void *prev;
} node_t;

static node_t *list_database[MAX_LIST];
static node_t *listPtr[MAX_LIST];
static int list_cnt[MAX_LIST];

static node_t *genNode(void)
{
    node_t *ndPtr = (node_t *)malloc(sizeof(node_t));

    if (ndPtr != NULL) {
        ndPtr->next = NULL;
        ndPtr->obj = NULL;
        ndPtr->prev = NULL;
    }

    return ndPtr;
}

static node_t *smmList(int list_nr, int index)
{
    node_t *ndPtr = list_database[list_nr];

    if (listPtr[list_nr] != NULL &&
        listPtr[list_nr]->index <= index) {
        ndPtr = listPtr[list_nr];
    }

    if (index < -1) {
        printf("[ERROR] smmList(): wrong index (%i)\n", index);
        return NULL;
    }

    if (index >= list_cnt[list_nr]) {
        printf("[ERROR] smmList(): index out of range (%i)\n",
               index);
        return NULL;
    }

    while (ndPtr != NULL) {
        if (ndPtr->index == index)
            break;

        ndPtr = ndPtr->next;
    }

    return ndPtr;
}

static int updateIndex(int list_nr)
{
    int index = 0;
    node_t *ndPtr = list_database[list_nr];

    while (ndPtr != NULL) {
        ndPtr->index = index++;
        ndPtr = ndPtr->next;
    }

    return index;
}

int smmdb_addTail(int list_nr, void *obj)
{
    node_t *ndPtr;
    node_t *newNdPtr;

    if (obj == NULL) {
        printf("[ERROR] smmdb_addTail(): NULL object\n");
        return -1;
    }

    newNdPtr = genNode();

    if (newNdPtr == NULL) {
        printf("[ERROR] smmdb_addTail(): allocation failed\n");
        return -1;
    }

    newNdPtr->obj = obj;

    if (list_database[list_nr] == NULL) {
        list_database[list_nr] = newNdPtr;
        newNdPtr->index = 0;
    }
    else {
        ndPtr = smmList(list_nr, list_cnt[list_nr] - 1);
        ndPtr->next = newNdPtr;
        newNdPtr->prev = ndPtr;
        newNdPtr->index = ndPtr->index + 1;
    }

    listPtr[list_nr] = newNdPtr;
    list_cnt[list_nr]++;

    return 0;
}

int smmdb_deleteData(int list_nr, int index)
{
    node_t *ndPrevPtr;
    node_t *ndNextPtr;
    node_t *delNdPtr;

    delNdPtr = smmList(list_nr, index);

    if (delNdPtr == NULL) {
        printf("[ERROR] smmdb_deleteData(): invalid index\n");
        return -1;
    }

    ndPrevPtr = delNdPtr->prev;

    if (ndPrevPtr != NULL)
        ndPrevPtr->next = delNdPtr->next;

    ndNextPtr = delNdPtr->next;

    if (ndNextPtr != NULL)
        ndNextPtr->prev = delNdPtr->prev;

    free(delNdPtr->obj);
    free(delNdPtr);

    list_cnt[list_nr]--;

    if (list_cnt[list_nr] == 0)
        list_database[list_nr] = NULL;
    else
        updateIndex(list_nr);

    return 0;
}

int smmdb_len(int list_nr)
{
    return list_cnt[list_nr];
}

void *smmdb_getData(int list_nr, int index)
{
    void *obj = NULL;
    node_t *ndPtr;

    ndPtr = smmList(list_nr, index);

    if (ndPtr != NULL) {
        obj = ndPtr->obj;
        listPtr[list_nr] = ndPtr;
    }

    if (obj == NULL) {
        printf("[ERROR] smmdb_getData(): no data at %i\n",
               index);
    }

    return obj;
}