#include "global.h"

/**
 * @brief 
 * SYNTAX: UPDATE <table_name> WHERE <condition> SET <column_name> = <value>
 */
bool syntacticParseUPDATE()
{
    logger.log("syntacticParseUPDATE");
    
    // SYNTAX: UPDATE table_name WHERE condition_column bin_op value SET column_name = new_value
    if (tokenizedQuery.size() != 10 || tokenizedQuery[2] != "WHERE" || tokenizedQuery[6] != "SET" || tokenizedQuery[8] != "=")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.queryType = UPDATE;
    parsedQuery.updateTableName = tokenizedQuery[1];
    parsedQuery.updateConditionColumn = tokenizedQuery[3];
    
    string binaryOperator = tokenizedQuery[4];
    if (binaryOperator == "<")
        parsedQuery.updateBinaryOperator = LESS_THAN;
    else if (binaryOperator == ">")
        parsedQuery.updateBinaryOperator = GREATER_THAN;
    else if (binaryOperator == "<=")
        parsedQuery.updateBinaryOperator = LEQ;
    else if (binaryOperator == ">=")
        parsedQuery.updateBinaryOperator = GEQ;
    else if (binaryOperator == "==")
        parsedQuery.updateBinaryOperator = EQUAL;
    else if (binaryOperator == "!=")
        parsedQuery.updateBinaryOperator = NOT_EQUAL;
    else
    {
        cout << "SYNTAX ERROR: Invalid operator" << endl;
        return false;
    }

    try
    {
        parsedQuery.updateConditionValue = stoi(tokenizedQuery[5]);
    }
    catch (...)
    {
        cout << "SYNTAX ERROR: Invalid condition value" << endl;
        return false;
    }

    parsedQuery.updateColumnName = tokenizedQuery[7];
    
    try
    {
        parsedQuery.updateValue = stoi(tokenizedQuery[9]);
    }
    catch (...)
    {
        cout << "SYNTAX ERROR: Invalid update value" << endl;
        return false;
    }

    return true;
}

bool semanticParseUPDATE()
{
    logger.log("semanticParseUPDATE");

    if (!tableCatalogue.isTable(parsedQuery.updateTableName))
    {
        cout << "SEMANTIC ERROR: Table " << parsedQuery.updateTableName << " doesn't exist" << endl;
        return false;
    }

    Table* table = tableCatalogue.getTable(parsedQuery.updateTableName);
    
    if (!table->isColumn(parsedQuery.updateConditionColumn))
    {
        cout << "SEMANTIC ERROR: Column " << parsedQuery.updateConditionColumn << " doesn't exist in table" << endl;
        return false;
    }

    if (!table->isColumn(parsedQuery.updateColumnName))
    {
        cout << "SEMANTIC ERROR: Column " << parsedQuery.updateColumnName << " doesn't exist in table" << endl;
        return false;
    }

    return true;
}

void executeUPDATE() {
    logger.log("executeUPDATE");
    Table* table = tableCatalogue.getTable(parsedQuery.updateTableName);
    
    int conditionColumnIndex = table->getColumnIndex(parsedQuery.updateConditionColumn);
    int updateColumnIndex = table->getColumnIndex(parsedQuery.updateColumnName);
    
    Cursor cursor = table->getCursor();
    vector<int> row;
    int rowIndex = 0;
    
    while (!(row = cursor.getNext()).empty()) {
        int conditionValue = row[conditionColumnIndex];
        bool satisfiesCondition = false;
        
        switch (parsedQuery.updateBinaryOperator) {
            case LESS_THAN:
                satisfiesCondition = (conditionValue < parsedQuery.updateConditionValue);
                break;
            case GREATER_THAN:
                satisfiesCondition = (conditionValue > parsedQuery.updateConditionValue);
                break;
            case LEQ:
                satisfiesCondition = (conditionValue <= parsedQuery.updateConditionValue);
                break;
            case GEQ:
                satisfiesCondition = (conditionValue >= parsedQuery.updateConditionValue);
                break;
            case EQUAL:
                satisfiesCondition = (conditionValue == parsedQuery.updateConditionValue);
                break;
            case NOT_EQUAL:
                satisfiesCondition = (conditionValue != parsedQuery.updateConditionValue);
                break;
            default:
                break;
        }
        
        if (satisfiesCondition) {
            row[updateColumnIndex] = parsedQuery.updateValue;
            table->updateRow(row, cursor.pageIndex, rowIndex % table->maxRowsPerBlock);
        }
        
        rowIndex++;
    }

    // flush the table
    bufferManager.flushTable(table->tableName);
    return;
}