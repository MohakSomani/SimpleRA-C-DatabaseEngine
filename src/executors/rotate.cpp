#include "global.h"

/**
 * @brief 
 * SYNTAX: ROTATE Matrix1
 */
bool syntacticParseROTATE()
{
    logger.log("syntacticParseROTATE");
    if (tokenizedQuery.size() != 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = ROTATE;
    parsedQuery.primaryMatrixName = tokenizedQuery[1];
    return true;
}


bool semanticParseROTATE()
{
    logger.log("semanticParseROTATE");
    if (!matrixCatalogue.isMatrix(parsedQuery.primaryMatrixName))
    {
        cout << "SEMANTIC ERROR: Matrix " + parsedQuery.primaryMatrixName + " doesn't exist" << endl;
        return false;
    }
    return true;
}


void executeROTATE()
{
    logger.log("executeROTATE");
    Matrix *matrix = matrixCatalogue.getMatrix(parsedQuery.primaryMatrixName);
    if(!matrix->rotate90())
        cout << "ERROR: Rotation failed" << endl;
    cout << "Matrix rotated successfully" << endl;
    return;
}