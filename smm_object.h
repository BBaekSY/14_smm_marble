#ifndef SMM_OBJECT_H
#define SMM_OBJECT_H

#define SMMNODE_TYPE_LECTURE     0
#define SMMNODE_TYPE_RESTAURANT  1
#define SMMNODE_TYPE_LABORATORY  2
#define SMMNODE_TYPE_HOME        3
#define SMMNODE_TYPE_GOTOLAB     4
#define SMMNODE_TYPE_FOODCHANCE  5
#define SMMNODE_TYPE_FESTIVAL    6

#define SMMNODE_GRADE_APLUS 0
#define SMMNODE_GRADE_AZERO 1
#define SMMNODE_GRADE_AMINU 2
#define SMMNODE_GRADE_BPLUS 3
#define SMMNODE_GRADE_BZERO 4
#define SMMNODE_GRADE_BMINU 5
#define SMMNODE_GRADE_CPLUS 6
#define SMMNODE_GRADE_CZERO 7
#define SMMNODE_GRADE_CMINU 8

#define MAX_GRADE 9

void *smmObj_genNodeGradeObj(
    const char *name,
    int type,
    int credit,
    int energy,
    int grade
);

const char *smmObj_getNodeGradeName(const void *ptr);
int smmObj_getNodeGradeType(const void *ptr);
int smmObj_getNodeGradeCredit(const void *ptr);
int smmObj_getNodeGradeEnergy(const void *ptr);
int smmObj_getNodeGradeGrade(const void *ptr);

const char *smmObj_getNodeName(int type);
const char *smmObj_getGradeName(int grade);

#endif