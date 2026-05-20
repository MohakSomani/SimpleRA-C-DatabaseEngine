#include "global.h"
#include "externalSort.h"

bool ExternalSort::sortTable(string tableName, vector<string> columnNames, vector<SortingOrder> sortingOrder) {
    logger.log("ExternalSort::sortTable");
    
    // Get table and column indices
    Table* table = tableCatalogue.getTable(tableName);
    if (!table) return false;
    
    vector<int> columnIndices;
    for (const string& colName : columnNames) {
        columnIndices.push_back(table->getColumnIndex(colName));
    }
    
    // Phase 1: Create initial sorted runs
    vector<string> initialRuns = createInitialRuns(tableName, columnIndices, sortingOrder);
    if (initialRuns.empty()) return false;
    
    // Phase 2: Merge the sorted runs
    string finalSortedFile = mergeRuns(initialRuns, tableName, columnIndices, sortingOrder);
    if (finalSortedFile.empty()) return false;
    
    // Phase 3: Load the sorted data back into the table (replacing original data)
    table->loadSortedData(finalSortedFile);
    
    return true;
}

bool ExternalSort::orderBy(string tableName, string columnName, SortingOrder sortingOrder, string resultTableName) {
    logger.log("ExternalSort::orderBy");
    
    // Get table and column indices
    Table* table = tableCatalogue.getTable(tableName);
    if (!table) return false;
    
    int columnIndice = table->getColumnIndex(columnName);
    vector<int> columnIndices;
    columnIndices.push_back(columnIndice);

    vector<SortingOrder> sortingOrders;
    sortingOrders.push_back(sortingOrder);
    
    // Phase 1: Create initial sorted runs
    vector<string> initialRuns = createInitialRuns(tableName, columnIndices, sortingOrders);
    if (initialRuns.empty()) return false;
    
    // Phase 2: Merge the sorted runs
    string finalSortedFile = mergeRuns(initialRuns, tableName, columnIndices, sortingOrders);
    if (finalSortedFile.empty()) return false;
    
    // Phase 3: Load the sorted data into a new table and insert into table catalogue
    Table *result = new Table(resultTableName, table->columns); 
    result->loadSortedData(finalSortedFile);
    tableCatalogue.insertTable(result);

    return true;
}


vector<string> ExternalSort::createInitialRuns(string tableName, vector<int> columnIndices, vector<SortingOrder> sortingOrder) {
    logger.log("ExternalSort::createInitialRuns");
    
    Table* table = tableCatalogue.getTable(tableName);
    if (!table) return {};
    
    vector<string> runFiles;
    vector<vector<int>> rows;
    int runNumber = 0;
    int blocksProcessed = 0;
    int totalRows = 0;
    
    // Process the table in chunks of MAX_SORT_BLOCKS
    while (blocksProcessed < table->blockCount) {
        rows.clear();
        totalRows = 0;
        
        // Read up to MAX_SORT_BLOCKS blocks into memory
        for (int i = 0; i < MAX_SORT_BLOCKS && blocksProcessed < table->blockCount; i++) {
            Page page(tableName, blocksProcessed);
            int pageRowCount = (blocksProcessed < table->rowsPerBlockCount.size()) ? 
                               table->rowsPerBlockCount[blocksProcessed] : 0;
                               
            // Read rows from this page
            for (int r = 0; r < pageRowCount; r++) {
                rows.push_back(page.getRow(r));
                totalRows++;
            }
            
            blocksProcessed++;
        }
        
        // Sort the rows in memory
        sortRows(rows, columnIndices, sortingOrder);
        
        // Write sorted run to a temporary file
        string runFile = writeRunToFile(tableName, runNumber, rows);
        runFiles.push_back(runFile);
        runNumber++;
    }
    
    return runFiles;
}

vector<vector<int>> ExternalSort::sortRows(vector<vector<int>>& rows, vector<int> columnIndices, vector<SortingOrder> sortingOrder) {
    // Sort rows in memory based on column indices and ordering
    sort(rows.begin(), rows.end(), [&](const vector<int>& a, const vector<int>& b) {
        for (size_t i = 0; i < columnIndices.size(); i++) {
            int colIndex = columnIndices[i];
            if (a[colIndex] != b[colIndex]) {
                return (sortingOrder[i] == SORT_ASC) ? (a[colIndex] < b[colIndex]) : (a[colIndex] > b[colIndex]);
            }
        }
        return false; // Equal rows
    });
    
    return rows;
}

string ExternalSort::writeRunToFile(string tableName, int runNumber, vector<vector<int>>& rows) {
    string runFileName = "../data/temp_" + tableName + "_run_" + to_string(runNumber) + ".bin";
    ofstream runFile(runFileName, ios::binary);
    
    // Write the number of rows and columns first
    int rowCount = rows.size();
    int colCount = rows.empty() ? 0 : rows[0].size();
    runFile.write((char*)&rowCount, sizeof(int));
    runFile.write((char*)&colCount, sizeof(int));
    
    // Write all rows
    for (const auto& row : rows) {
        for (int val : row) {
            runFile.write((char*)&val, sizeof(int));
        }
    }
    
    runFile.close();
    return runFileName;
}

string ExternalSort::mergeRuns(vector<string> runFiles, string tableName, vector<int> columnIndices, vector<SortingOrder> sortingOrder) {
    logger.log("ExternalSort::mergeRuns");
    
    // If there's only one run, we're done
    if (runFiles.size() == 1) return runFiles[0];
    
    vector<string> newRunFiles;
    int mergePassNumber = 0;
    
    while (runFiles.size() > 1) {
        // Merge runs in groups (up to MAX_SORT_BLOCKS-1 runs at a time, leaving 1 block for output)
        for (size_t i = 0; i < runFiles.size(); i += (MAX_SORT_BLOCKS - 1)) {
            vector<string> runsToMerge;
            for (size_t j = i; j < min(i + MAX_SORT_BLOCKS - 1, runFiles.size()); j++) {
                runsToMerge.push_back(runFiles[j]);
            }
            
            // If we have only one run in this group, just add it to the next level
            if (runsToMerge.size() == 1) {
                newRunFiles.push_back(runsToMerge[0]);
                continue;
            }
            
            // Otherwise, merge these runs
            string mergedFileName = "../data/temp_" + tableName + "_merged_" + 
                                     to_string(mergePassNumber) + "_" + 
                                     to_string(newRunFiles.size()) + ".bin";
            
            // Open all input files
            vector<ifstream> inputStreams;
            vector<int> rowCounts, colCounts;
            vector<vector<int>> currentRows;
            vector<int> currentRowIndices;
            
            for (const string& runFile : runsToMerge) {
                inputStreams.emplace_back(runFile, ios::binary);
                int rowCount, colCount;
                inputStreams.back().read((char*)&rowCount, sizeof(int));
                inputStreams.back().read((char*)&colCount, sizeof(int));
                rowCounts.push_back(rowCount);
                colCounts.push_back(colCount);
                
                // Read first row from each run
                if (rowCount > 0) {
                    vector<int> row(colCount);
                    for (int& val : row) {
                        inputStreams.back().read((char*)&val, sizeof(int));
                    }
                    currentRows.push_back(row);
                    currentRowIndices.push_back(0);
                }
            }
            
            // Open output file
            ofstream outputStream(mergedFileName, ios::binary);
            
            // Calculate total row count and write header
            int totalRows = 0;
            for (int count : rowCounts) totalRows += count;
            int colCount = colCounts.empty() ? 0 : colCounts[0];
            outputStream.write((char*)&totalRows, sizeof(int));
            outputStream.write((char*)&colCount, sizeof(int));
            
            // Create priority queue for K-way merge
            auto compareRows = [&](const pair<int, vector<int>>& a, const pair<int, vector<int>>& b) {
                for (size_t i = 0; i < columnIndices.size(); i++) {
                    int colIndex = columnIndices[i];
                    if (a.second[colIndex] != b.second[colIndex]) {
                        return (sortingOrder[i] == SORT_ASC) ? 
                               (a.second[colIndex] > b.second[colIndex]) : 
                               (a.second[colIndex] < b.second[colIndex]);
                    }
                }
                return false; // Equal rows
            };
            
            priority_queue<pair<int, vector<int>>, 
                           vector<pair<int, vector<int>>>, 
                           decltype(compareRows)> minHeap(compareRows);
            
            // Initialize the min-heap with the first row from each run
            for (size_t i = 0; i < currentRows.size(); i++) {
                minHeap.push({i, currentRows[i]});
            }
            
            // Perform K-way merge
            while (!minHeap.empty()) {
                auto [runIndex, row] = minHeap.top();
                minHeap.pop();
                
                // Write row to output
                for (int val : row) {
                    outputStream.write((char*)&val, sizeof(int));
                }
                
                // Read next row from the same run if available
                currentRowIndices[runIndex]++;
                if (currentRowIndices[runIndex] < rowCounts[runIndex]) {
                    vector<int> nextRow(colCounts[runIndex]);
                    for (int& val : nextRow) {
                        inputStreams[runIndex].read((char*)&val, sizeof(int));
                    }
                    minHeap.push({runIndex, nextRow});
                }
            }
            
            // Close all files
            for (auto& stream : inputStreams) stream.close();
            outputStream.close();
            
            // Add the merged file to the new runs
            newRunFiles.push_back(mergedFileName);
            
            // Clean up temporary run files
            for (const string& runFile : runsToMerge) {
                remove(runFile.c_str());
            }
        }
        
        runFiles = newRunFiles;
        newRunFiles.clear();
        mergePassNumber++;
    }
    
    return runFiles[0]; // Final sorted file
}

bool ExternalSort::readPageIntoRows(Page& page, vector<vector<int>>& rows, int& rowCount) {
    for (int i = 0; i < rowCount; i++) {
        rows.push_back(page.getRow(i));
    }
    return true;
}

void ExternalSort::writeRowsToPage(Page& page, vector<vector<int>>& rows, int rowCount) {
    // Page constructor will handle writing the rows
}
