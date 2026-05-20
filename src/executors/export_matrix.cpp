#include "global.h"

/**
 * @brief 
 * SYNTAX: EXPORT MATRIX Matrix
 */
bool syntacticParseEXPORT_MATRIX()
{
    logger.log("syntacticParseEXPORT_MATRIX");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = EXPORT_MATRIX;
    parsedQuery.primaryMatrixName = tokenizedQuery[2];
    return true;
}


bool semanticParseEXPORT_MATRIX()
{
    logger.log("semanticParseEXPORT_MATRIX");
    if (!matrixCatalogue.isMatrix(parsedQuery.primaryMatrixName))
    {
        cout << "SEMANTIC ERROR: Matrix " + parsedQuery.primaryMatrixName + " doesn't exist" << endl;
        return false;
    }
    return true;
}

void executeEXPORT_MATRIX()
{
    logger.log("executeEXPORT_MATRIX");
    Matrix *matrix = matrixCatalogue.getMatrix(parsedQuery.primaryMatrixName);
    if(!matrix->exportToCSV())
        cout << "ERROR: Export failed" << endl;
    
    return;
}