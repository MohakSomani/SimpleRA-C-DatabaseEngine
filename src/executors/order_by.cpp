#include "global.h"

/**
 * @brief 
 * SYNTAX: R <- ORDER BY attribute-name ASC|DESC ON table-name
 */
bool syntacticParseORDERBY(){
    logger.log("syntacticParseORDERBY");
    
    if (tokenizedQuery.size() != 7 || tokenizedQuery[2] != "BY" || tokenizedQuery[5] != "ON")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }    
    
    parsedQuery.queryType = ORDER_BY;
    parsedQuery.orderByResultRelationName = tokenizedQuery[0];
    parsedQuery.orderByColumnName = tokenizedQuery[3];
    parsedQuery.orderByRelationName = tokenizedQuery[6];

    if (tokenizedQuery[4] == "ASC")
        parsedQuery.orderBySortingStrategy = ASC;
    else if (tokenizedQuery[4] == "DESC")
        parsedQuery.orderBySortingStrategy = DESC;
    else
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    return true;
}


bool semanticParseORDERBY(){
    logger.log("semanticParseORDERBY");

    

    return true;
}

void executeORDERBY(){
    logger.log("executeORDERBY");
    cout << "To be implemneted...";
}