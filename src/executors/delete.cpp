#include "global.h"

bool syntacticParseDELETE()
{
    logger.log("syntacticParseDELETE");
    // Expect: DELETE FROM table_name WHERE column op value
    if (tokenizedQuery.size() != 7 || tokenizedQuery[1] != "FROM" || tokenizedQuery[3] != "WHERE") {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = DELETE;
    parsedQuery.deleteRelationName = tokenizedQuery[2];
    parsedQuery.deleteConditionColumn = tokenizedQuery[4];
    string op = tokenizedQuery[5];
    if (op == "<") parsedQuery.deleteBinaryOperator = LESS_THAN;
    else if (op == ">") parsedQuery.deleteBinaryOperator = GREATER_THAN;
    else if (op == "<=") parsedQuery.deleteBinaryOperator = LEQ;
    else if (op == ">=") parsedQuery.deleteBinaryOperator = GEQ;
    else if (op == "==") parsedQuery.deleteBinaryOperator = EQUAL;
    else if (op == "!=") parsedQuery.deleteBinaryOperator = NOT_EQUAL;
    else { cout << "SYNTAX ERROR: Invalid operator" << endl; return false; }
    try { parsedQuery.deleteConditionValue = stoi(tokenizedQuery[6]); }
    catch (...) { cout << "SYNTAX ERROR: Invalid value" << endl; return false; }
    return true;
}

bool semanticParseDELETE()
{
    logger.log("semanticParseDELETE");
    if (!tableCatalogue.isTable(parsedQuery.deleteRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    Table* table = tableCatalogue.getTable(parsedQuery.deleteRelationName);
    if (!table->isColumn(parsedQuery.deleteConditionColumn)) {
        cout << "SEMANTIC ERROR: Column doesn't exist" << endl;
        return false;
    }
    return true;
}

void executeDELETE()
{
    logger.log("executeDELETE");
    string tableName = parsedQuery.deleteRelationName;
    if (!tableCatalogue.isTable(tableName)) return;
    Table* table = tableCatalogue.getTable(tableName);

    // DEBUG: print initial table state and condition
    // cout << "[DEBUG delete] Starting DELETE on table '" << tableName
    //      << "' where " << parsedQuery.deleteConditionColumn
    //      << " (colIdx=" << table->getColumnIndex(parsedQuery.deleteConditionColumn) << ")"
    //      << " op=" << parsedQuery.deleteBinaryOperator
    //      << " value=" << parsedQuery.deleteConditionValue << endl;
    // cout << "[DEBUG delete] Before DELETE: blockCount=" << table->blockCount
    //      << ", rowCount=" << table->rowCount << endl;
    // cout << "[DEBUG delete] Indexed columns before DELETE: ";
    for (auto &kv : table->indexedColumns) cout << kv.first << "=" << kv.second << ", ";
    cout << endl;

    int colIdx = table->getColumnIndex(parsedQuery.deleteConditionColumn);

    // Collect survivors and count deletions
    vector<vector<int>> survivors;
    int deletedCount = 0;
    Cursor cursor(tableName, 0);
    vector<int> row;
    while ((row = cursor.getNext()).size() > 0) {
        if (evaluateBinOp(row[colIdx], parsedQuery.deleteConditionValue, parsedQuery.deleteBinaryOperator))
            ++deletedCount;
        else
            survivors.push_back(row);
    }
    // DEBUG: survivors size and deletedCount
    // cout << "[DEBUG delete] Collected " << survivors.size()
    //      << " survivors, deletedCount=" << deletedCount << endl;
    if (deletedCount == 0) {
        cout << "No rows deleted" << endl;
        return;
    }

    // Capture original index strategies for restoration
    vector<pair<string,IndexingStrategy>> idxs;
    for (auto &kv : table->indexedColumns) {
        if (kv.second)
            idxs.emplace_back(kv.first, table->indexingStrategies[kv.first]);
    }
    // cout << "[DEBUG delete] Original indexes: ";
    // for (auto &p : idxs) cout << p.first << "=" << p.second << ", ";
    // cout << endl;

    // Drop existing indexes
    // cout << "[DEBUG delete] Dropping all indexes" << endl;
    table->dropAllIndexes();
    // cout << "[DEBUG delete] Index map after drop: size="
    //      << table->indexedColumns.size() << endl;

    // Unload old data pages
    // cout << "[DEBUG delete] Unloading pages and flushing buffer" << endl;
    table->unload();
    bufferManager.flushTable(tableName);

    // Reset table metadata
    // cout << "[DEBUG delete] Resetting metadata" << endl;
    table->blockCount = 0;
    table->rowCount = 0;
    table->rowsPerBlockCount.clear();
    table->distinctValuesPerColumnCount = vector<uint>(table->columnCount, 0);
    table->distinctValuesInColumns = vector<unordered_set<int>>(table->columnCount);

    // Create new blocks with survivor rows
    // cout << "[DEBUG delete] Reconstructing table with survivor rows" << endl;
    vector<int> tempRow(table->columnCount, 0);
    vector<vector<int>> rowsInPage(table->maxRowsPerBlock, tempRow);
    int pageCounter = 0;
    
    for (const auto& survivorRow : survivors) {
        for (int columnCounter = 0; columnCounter < table->columnCount; columnCounter++) {
            rowsInPage[pageCounter][columnCounter] = survivorRow[columnCounter];
        }
        pageCounter++;
        table->updateStatistics(survivorRow);
        
        if (pageCounter == table->maxRowsPerBlock) {
            bufferManager.writePage(table->tableName, table->blockCount, rowsInPage, pageCounter);
            table->blockCount++;
            table->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }
    
    // Write final page if there are remaining rows
    if (pageCounter > 0) {
        bufferManager.writePage(table->tableName, table->blockCount, rowsInPage, pageCounter);
        table->blockCount++;
        table->rowsPerBlockCount.emplace_back(pageCounter);
    }

    // cout << "[DEBUG delete] After reconstruction: blockCount=" << table->blockCount
    //      << ", rowCount=" << table->rowCount << endl;

    // Recreate indexes
    // cout << "[DEBUG delete] Recreating indexes" << endl;
    for (auto &p : idxs) {
        // cout << "[DEBUG delete] Creating index on " << p.first << endl;
        table->createIndex(p.first, p.second);
    }

    // cout << "[DEBUG delete] Final table: blockCount=" << table->blockCount
    //      << ", rowCount=" << table->rowCount << endl;
    cout << deletedCount << " rows deleted" << endl;
}