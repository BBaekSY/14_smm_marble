#include <string.h>
#include "smm_common.h"
#include "smm_object.h"

typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_nodeGrade_t;

static const char smmNodeName[][20] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static const char smmGradeName[][3] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

void *smmObj_genNodeGradeObj(
    const char *name,
    int type,
    int credit,
    int energy,
    int grade)
{
    smmObj_nodeGrade_t *ptr = malloc(sizeof(*ptr));

    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';

    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

const char *smmObj_getNodeGradeName(const void *ptr)
{
    const smmObj_nodeGrade_t *obj = ptr;
    return obj->name;
}

int smmObj_getNodeGradeType(const void *ptr)
{
    const smmObj_nodeGrade_t *obj = ptr;
    return obj->type;
}

int smmObj_getNodeGradeCredit(const void *ptr)
{
    const smmObj_nodeGrade_t *obj = ptr;
    return obj->credit;
}

int smmObj_getNodeGradeEnergy(const void *ptr)
{
    const smmObj_nodeGrade_t *obj = ptr;
    return obj->energy;
}

int smmObj_getNodeGradeGrade(const void *ptr)
{
    const smmObj_nodeGrade_t *obj = ptr;
    return obj->grade;
}

const char *smmObj_getNodeName(int type)
{
    if (type < 0 || type > 6)
        return "Unknown";

    return smmNodeName[type];
}

const char *smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= MAX_GRADE)
        return "?";

    return smmGradeName[grade];
}