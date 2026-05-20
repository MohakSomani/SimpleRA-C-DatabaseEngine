#ifndef EXTERNAL_SORT_H
#define EXTERNAL_SORT_H

#include <vector>
#include <string>
#include <queue>
#include <fstream>
#include "page.h"
#include "table.h" // Include table.h to use its definition of SortingOrder

using namespace std;

// Maximum number of blocks for external sort
const int MAX_SORT_BLOCKS = 10;

class ExternalSort {
public:
    // Main entry point for external sort
    static bool sortTable(string tableName, vector<string> columnNames, vector<SortingOrder> sortingOrder);
    static bool orderBy(string tableName, string columnNames, SortingOrder sortingOrder, string resultTableName);

private:
    // Helper functions for external sort
    static vector<string> createInitialRuns(string tableName, vector<int> columnIndices, vector<SortingOrder> sortingOrder);
    static string mergeRuns(vector<string> runFiles, string tableName, vector<int> columnIndices, vector<SortingOrder> sortingOrder);
    static vector<vector<int>> sortRows(vector<vector<int>>& rows, vector<int> columnIndices, vector<SortingOrder> sortingOrder);
    static string writeRunToFile(string tableName, int runNumber, vector<vector<int>>& rows);
    static bool readPageIntoRows(Page& page, vector<vector<int>>& rows, int& rowCount);
    static void writeRowsToPage(Page& page, vector<vector<int>>& rows, int rowCount);
};

#endif // EXTERNAL_SORT_H
