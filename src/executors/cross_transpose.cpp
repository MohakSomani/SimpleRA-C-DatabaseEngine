#include "global.h"

/**
 * @brief 
 * SYNTAX: CROSSTRANSPOSE Matrix1 Matrix2
 */
bool syntacticParseCROSSTRANSPOSE()
{
    logger.log("syntacticParseCROSSTRANSPOSE");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = CROSSTRANSPOSE;
    parsedQuery.primaryMatrixName = tokenizedQuery[1];
    parsedQuery.secondaryMatrixName = tokenizedQuery[2];
    return true;
}

bool semanticParseCROSSTRANSPOSE()
{
    logger.log("semanticParseCROSSTRANSPOSE");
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


void executeCROSSTRANSPOSE()
{
    logger.log("executeCROSSTRANSPOSE");
    Matrix *matrix1 = matrixCatalogue.getMatrix(parsedQuery.primaryMatrixName);
    Matrix *matrix2 = matrixCatalogue.getMatrix(parsedQuery.secondaryMatrixName);

    if(!Matrix::crossTranspose(*matrix1, *matrix2))
        cout << "ERROR: Cross Transpose failed" << endl;

    return;
}