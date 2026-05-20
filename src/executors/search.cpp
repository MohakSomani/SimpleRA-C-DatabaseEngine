#include "global.h"
/**
 * @brief
 * SYNTAX: res_table <- SEARCH FROM table_name WHERE condition
 */
bool syntacticParseSEARCH()
{
    logger.log("syntacticParseSEARCH");

    // Check for arrow syntax: RES <- SEARCH FROM A WHERE e >= 47
    if (tokenizedQuery.size() == 9 && tokenizedQuery[1] == "<-" && tokenizedQuery[2] == "SEARCH" &&
        tokenizedQuery[3] == "FROM" && tokenizedQuery[5] == "WHERE")
    {
        parsedQuery.queryType = SEARCH;
        parsedQuery.searchResultTableName = tokenizedQuery[0]; // Result table name (RES)
        parsedQuery.searchRelationName = tokenizedQuery[4];    // Source table name (A)
        parsedQuery.searchConditionColumn = tokenizedQuery[6]; // Column name (e)

        string binaryOperator = tokenizedQuery[7];                  // Operator (>=)
        parsedQuery.searchConditionValue = stoi(tokenizedQuery[8]); // Value (47)

        // Process the binary operator
        if (binaryOperator == "<")
            parsedQuery.searchBinaryOperator = LESS_THAN;
        else if (binaryOperator == ">")
            parsedQuery.searchBinaryOperator = GREATER_THAN;
        else if (binaryOperator == "<=")
            parsedQuery.searchBinaryOperator = LEQ;
        else if (binaryOperator == ">=")
            parsedQuery.searchBinaryOperator = GEQ;
        else if (binaryOperator == "==")
            parsedQuery.searchBinaryOperator = EQUAL;
        else if (binaryOperator == "!=")
            parsedQuery.searchBinaryOperator = NOT_EQUAL;
        else
        {
            cout << "SYNTAX ERROR: Invalid operator" << endl;
            return false;
        }

        return true;
    }
    else
    {
        cout << "SYNTAX ERROR: Expected format 'res_table <- SEARCH FROM table_name WHERE column operator value'" << endl;
        return false;
    }
}
bool semanticParseSEARCH()
{
    logger.log("semanticParseSEARCH");
    if (!tableCatalogue.isTable(parsedQuery.searchRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    if (tableCatalogue.isTable(parsedQuery.searchResultTableName))
    {
        cout << "SEMANTIC ERROR: Result table already exists" << endl;
        return false;
    }
    return true;
}
void executeSEARCH()
{
    logger.log("executeSEARCH");
    Table *table = tableCatalogue.getTable(parsedQuery.searchRelationName);
    if (!table)
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return;
    }

    // Create a new table for the result
    Table *resultTable = new Table(parsedQuery.searchResultTableName, table->columns);

    // Get column index for the search condition
    int columnIndex = table->getColumnIndex(parsedQuery.searchConditionColumn);
    string columnName = parsedQuery.searchConditionColumn;

    // Check if the column is already indexed
    bool isColumnIndexed = (table->indexedColumns.count(columnName) && table->indexedColumns[columnName]);

    // Create index if not already indexed
    if (!isColumnIndexed)
    {
        // cout << "Creating index on column " << columnName << " to optimize search..." << endl;

        // Choose appropriate indexing strategy based on the operation
        IndexingStrategy strategy;
        if (parsedQuery.searchBinaryOperator == EQUAL)
        {
            strategy = HASH; // Hash index works well for equality
        }
        else
        {
            strategy = BTREE; // B-Tree for range queries
        }

        // Create the index
        table->createIndex(columnName, strategy);
        // cout << "Index created successfully." << endl;
    }

    // After ensuring index exists, decide on using index or full scan
    bool anyRow = false;
    bool indexScan = false;
    if (table->indexedColumns[columnName] && table->indexingStrategies[columnName] != NOTHING) {
        // cout << "Using index on column " << columnName << " for search..." << endl;
        auto &meta = table->indexMetadataMap[columnName];
        // cout << "Index pages: " << meta.totalPages << ", rootPage=" << meta.rootPage << endl;
        for (int pg = meta.rootPage; pg < meta.totalPages; ++pg) {
            // cout << "Scanning index page " << pg << endl;
            IndexPage ip = table->loadIndexPage(pg, columnName);
            auto &ents = ip.getEntries();
            if (!ents.empty()) indexScan = true;
            for (auto &e : ents) {
                int key = e.first;
                bool match = false;
                switch (parsedQuery.searchBinaryOperator) {
                    case EQUAL:        match = (key == parsedQuery.searchConditionValue); break;
                    case NOT_EQUAL:    match = (key != parsedQuery.searchConditionValue); break;
                    case GREATER_THAN: match = (key >  parsedQuery.searchConditionValue); break;
                    case LESS_THAN:    match = (key <  parsedQuery.searchConditionValue); break;
                    case GEQ:          match = (key >= parsedQuery.searchConditionValue); break;
                    case LEQ:          match = (key <= parsedQuery.searchConditionValue); break;
                    default: break;
                }
                if (!match) continue;
                Page page = bufferManager.getPage(table->tableName, e.second.first);
                auto row = page.getRow(e.second.second);
                // cout << "  -> matched key="<< key <<" at block="<< e.second.first <<",offset="<< e.second.second << endl;
                resultTable->writeRow<int>(row);
                anyRow = true;
            }
        }
        if (!indexScan) {
            // cout << "Index scan yielded no entries; falling back to full scan..." << endl;
        }
    }
    // Fallback full table scan if index not used or found nothing
    if (!indexScan || !anyRow) {
        // cout << "Performing full table scan..." << endl;
        Cursor scanCursor(table->tableName, 0);
        vector<int> row;
        while ((row = scanCursor.getNext()).size() > 0) {
            int val = row[table->getColumnIndex(columnName)];
            bool match = false;
            switch (parsedQuery.searchBinaryOperator) {
                case EQUAL:        match = (val == parsedQuery.searchConditionValue); break;
                case NOT_EQUAL:    match = (val != parsedQuery.searchConditionValue); break;
                case GREATER_THAN: match = (val >  parsedQuery.searchConditionValue); break;
                case LESS_THAN:    match = (val <  parsedQuery.searchConditionValue); break;
                case GEQ:          match = (val >= parsedQuery.searchConditionValue); break;
                case LEQ:          match = (val <= parsedQuery.searchConditionValue); break;
                default: break;
            }
            if (match) {
                resultTable->writeRow<int>(row);
                anyRow = true;
            }
        }
    }

    // Finalize result: only register table if matches found
    if (anyRow) {
        resultTable->blockify();
        tableCatalogue.insertTable(resultTable);
        cout << "SEARCH operation completed. Result table: " << parsedQuery.searchResultTableName << endl;
    } else {
        cout << "Empty result table" << endl;
        delete resultTable;
    }
}