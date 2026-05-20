#include "global.h"

/**
 * @brief
 * SYNTAX: INSERT INTO table_name ( col1 = val1, col2 = val2, col3 = val3 ... )
 */
bool syntacticParseINSERT()
{
    logger.log("syntacticParseINSERT");
    // Expect: INSERT INTO table_name ( col = val, ... )
    if (tokenizedQuery.size() < 7 || tokenizedQuery[1] != "INTO") {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = INSERT;
    parsedQuery.insertTableName = tokenizedQuery[2];
    // Check opening and closing parentheses
    if (tokenizedQuery[3] != "(") {
        cout << "SYNTAX ERROR: Missing opening parenthesis" << endl;
        return false;
    }
    if (tokenizedQuery.back() != ")") {
        cout << "SYNTAX ERROR: Missing closing parenthesis" << endl;
        return false;
    }
    // Parse triplets: col, =, val
    vector<pair<string,int>> columnValuePairs;
    size_t n = tokenizedQuery.size();
    if ((n - 5) % 3 != 0) {
        cout << "SYNTAX ERROR: Invalid column-value list" << endl;
        return false;
    }
    for (size_t i = 4; i + 2 < n - 1; i += 3) {
        string col = tokenizedQuery[i];
        if (tokenizedQuery[i+1] != "=") {
            cout << "SYNTAX ERROR: Expected '='" << endl;
            return false;
        }
        int val;
        try { val = stoi(tokenizedQuery[i+2]); }
        catch (...) { cout << "SYNTAX ERROR: Invalid value" << endl; return false; }
        columnValuePairs.emplace_back(col, val);
    }
    if (columnValuePairs.empty()) {
        cout << "SYNTAX ERROR: At least one column-value pair required" << endl;
        return false;
    }
    parsedQuery.insertColumnValuePairs = columnValuePairs;
    return true;
}


bool semanticParseINSERT()
{
    logger.log("semanticParseINSERT");

    if (!tableCatalogue.isTable(parsedQuery.insertTableName))
    {
        cout << "SEMANTIC ERROR: Table doesn't exist" << endl;
        return false;
    }

    Table* table = tableCatalogue.getTable(parsedQuery.insertTableName);
    
    // Check if all columns exist
    for (const auto& pair : parsedQuery.insertColumnValuePairs)
    {
        if (!table->isColumn(pair.first))
        {
            cout << "SEMANTIC ERROR: Column " << pair.first << " doesn't exist" << endl;
            return false;
        }
    }

    return true;
}

void executeINSERT()
{
    logger.log("executeINSERT");
    
    Table* table = tableCatalogue.getTable(parsedQuery.insertTableName);

    if (!table)
        return;

    // Create a row with default values (0)
    vector<int> row(table->columnCount, 0);
    // Fill in the specified values
    for (const auto& pair : parsedQuery.insertColumnValuePairs)
    {
        int columnIndex = table->getColumnIndex(pair.first);
        if (columnIndex != -1)
            row[columnIndex] = pair.second;
    }


    // Insert the row into the table
    table->insertRow(row);

    // flush the table to ensure data is written
    bufferManager.flushTable(table->tableName);

    // Debug: report index updates for this insert
    for (const auto &idx : table->indexedColumns) {
        if (idx.second) {
            const string &col = idx.first;
            int colIdx = table->getColumnIndex(col);
            int key = row[colIdx];
            int blockNum = table->blockCount - 1;
            int offset = table->rowsPerBlockCount[blockNum] - 1;
            cout << "Updated index on column '" << col << "': key="
                 << key << " at block=" << blockNum
                 << ", offset=" << offset << endl;
        }
    }
    
    cout << "Row inserted successfully" << endl;
}