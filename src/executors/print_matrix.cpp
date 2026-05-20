#include "global.h"

/**
 * @brief Print the matrix
 * 
 * @SYNTAX: PRINT MATRIX Matrix1
 */
bool syntacticParsePRINT_MATRIX()
{
    logger.log("syntacticParsePRINT_MATRIX");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = PRINT_MATRIX;
    parsedQuery.primaryMatrixName = tokenizedQuery[2];
    return true;
}

bool semanticParsePRINT_MATRIX()
{
    logger.log("semanticParsePRINT_MATRIX");
    if (!matrixCatalogue.isMatrix(parsedQuery.primaryMatrixName))
    {
        cout << "SEMANTIC ERROR: Matrix " + parsedQuery.primaryMatrixName + " doesn't exist" << endl;
        return false;
    }
    return true;
}

void executePRINT_MATRIX()
{
    logger.log("executePRINT_MATRIX");
    Matrix *matrix = matrixCatalogue.getMatrix(parsedQuery.primaryMatrixName);
    matrix->print();
    return;
}