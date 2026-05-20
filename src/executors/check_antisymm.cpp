#include "global.h"

/**
 * @brief 
 * SYNTAX: CHECK_ANTISYMM Matrix1 Matrix2
 */
bool syntacticParseCHECKANTISYM()
{
    logger.log("syntacticParseCHECK_ANTISYMM");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = CHECKANTISYM;
    parsedQuery.primaryMatrixName = tokenizedQuery[1];
    parsedQuery.secondaryMatrixName = tokenizedQuery[2];
    return true;
}

bool semanticParseCHECKANTISYM()
{
    logger.log("semanticParseCHECK_ANTISYMM");
    if (!matrixCatalogue.isMatrix(parsedQuery.primaryMatrixName))
    {
        cout << "SEMANTIC ERROR: Matrix " + parsedQuery.primaryMatrixName + " doesn't exist" << endl;
        return false;
    }
    if (!matrixCatalogue.isMatrix(parsedQuery.secondaryMatrixName))
    {
        cout << "SEMANTIC ERROR: Matrix " + parsedQuery.secondaryMatrixName + " doesn't exist" << endl;
        return false;
    }
    return true;
}

void executeCHECKANTISYM()
{
    logger.log("executeCHECK_ANTISYMM");
    Matrix *matrix1 = matrixCatalogue.getMatrix(parsedQuery.primaryMatrixName);
    Matrix *matrix2 = matrixCatalogue.getMatrix(parsedQuery.secondaryMatrixName);

    bool res = Matrix::areAntisymmetric(*matrix1, *matrix2);

    cout << (res ? "TRUE" : "FALSE") << endl;
    return;
}