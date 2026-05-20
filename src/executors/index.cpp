#include "global.h"
/**
 * @brief 
 * SYNTAX: INDEX ON column_name FROM relation_name USING indexing_strategy
 * indexing_strategy: ASC | DESC | NOTHING
 */
bool syntacticParseINDEX()
{
    logger.log("syntacticParseINDEX");
    if (tokenizedQuery.size() != 7 || tokenizedQuery[1] != "ON" || tokenizedQuery[3] != "FROM" || tokenizedQuery[5] != "USING")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = INDEX;
    parsedQuery.indexColumnName = tokenizedQuery[2];
    parsedQuery.indexRelationName = tokenizedQuery[4];
    string indexingStrategy = tokenizedQuery[6];
    if (indexingStrategy == "BTREE")
        parsedQuery.indexingStrategy = BTREE;
    else if (indexingStrategy == "HASH")
        parsedQuery.indexingStrategy = HASH;
    else if (indexingStrategy == "NOTHING")
        parsedQuery.indexingStrategy = NOTHING;
    else
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    return true;
}

bool semanticParseINDEX()
{
    logger.log("semanticParseINDEX");
    if (!tableCatalogue.isTable(parsedQuery.indexRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    if (!tableCatalogue.isColumnFromTable(parsedQuery.indexColumnName, parsedQuery.indexRelationName))
    {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    Table* table = tableCatalogue.getTable(parsedQuery.indexRelationName);
    if(table->indexedColumns.count(parsedQuery.indexColumnName) && 
       table->indexedColumns[parsedQuery.indexColumnName]){
        cout << "SEMANTIC ERROR: Column already indexed" << endl;
        return false;
    }
    return true;
}

void executeINDEX() {   
    logger.log("executeINDEX");
    
    // Get the table object
    Table* table = tableCatalogue.getTable(parsedQuery.indexRelationName);
    
    if (!table) {
        cout << "ERROR: Table " << parsedQuery.indexRelationName << " does not exist" << endl;
        return;
    }
    
    // Check if column exists
    if (!table->isColumn(parsedQuery.indexColumnName)) {
        cout << "ERROR: Column " << parsedQuery.indexColumnName << " does not exist in table " << parsedQuery.indexRelationName << endl;
        return;
    }
    
    // Check if column is already indexed
    if (table->indexedColumns.count(parsedQuery.indexColumnName) && table->indexedColumns[parsedQuery.indexColumnName]) {
        cout << "ERROR: Column " << parsedQuery.indexColumnName << " in table " << parsedQuery.indexRelationName << " is already indexed" << endl;
        return;
    }
    
    // Create index using the specified strategy
    bool success = table->createIndex(parsedQuery.indexColumnName, parsedQuery.indexingStrategy);
    
    if (success) {
        string strategyName;
        switch (parsedQuery.indexingStrategy) {
            case BTREE:
                strategyName = "B-TREE";
                break;
            case HASH:
                strategyName = "HASH";
                break;
            default:
                strategyName = "NONE";
        }
        cout << "Successfully created " << strategyName << " index on column " << parsedQuery.indexColumnName 
             << " in table " << parsedQuery.indexRelationName << endl;
    } else {
        cout << "Error creating index on column " << parsedQuery.indexColumnName << endl;
    }
}