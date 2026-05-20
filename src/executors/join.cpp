#include "global.h"
/**
 * @brief
 * SYNTAX: R <- JOIN relation_name1, relation_name2 ON column_name1 bin_op column_name2
 */
bool syntacticParseJOIN()
{
    logger.log("syntacticParseJOIN");
    if (tokenizedQuery.size() != 8 || tokenizedQuery[5] != "ON")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = JOIN;
    parsedQuery.joinResultRelationName = tokenizedQuery[0];
    parsedQuery.joinFirstRelationName = tokenizedQuery[3];
    parsedQuery.joinSecondRelationName = tokenizedQuery[4];
    parsedQuery.joinFirstColumnName = tokenizedQuery[6];
    parsedQuery.joinSecondColumnName = tokenizedQuery[7];

    // assume that the JOIN operator is always EQUAL (EQUI JOIN)
    parsedQuery.joinBinaryOperator = EQUAL;

    // string binaryOperator = tokenizedQuery[7];
    // if (binaryOperator == "<")
    //     parsedQuery.joinBinaryOperator = LESS_THAN;
    // else if (binaryOperator == ">")
    //     parsedQuery.joinBinaryOperator = GREATER_THAN;
    // else if (binaryOperator == ">=" || binaryOperator == "=>")
    //     parsedQuery.joinBinaryOperator = GEQ;
    // else if (binaryOperator == "<=" || binaryOperator == "=<")
    //     parsedQuery.joinBinaryOperator = LEQ;
    // else if (binaryOperator == "==")
    //     parsedQuery.joinBinaryOperator = EQUAL;
    // else if (binaryOperator == "!=")
    //     parsedQuery.joinBinaryOperator = NOT_EQUAL;
    // else
    // {
    //     cout << "SYNTAX ERROR" << endl;
    //     return false;
    // }
    return true;
}

bool semanticParseJOIN()
{
    logger.log("semanticParseJOIN");

    if (tableCatalogue.isTable(parsedQuery.joinResultRelationName))
    {
        cout << "SEMANTIC ERROR: Resultant relation already exists" << endl;
        return false;
    }

    if (!tableCatalogue.isTable(parsedQuery.joinFirstRelationName) || !tableCatalogue.isTable(parsedQuery.joinSecondRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }

    if (!tableCatalogue.isColumnFromTable(parsedQuery.joinFirstColumnName, parsedQuery.joinFirstRelationName) || !tableCatalogue.isColumnFromTable(parsedQuery.joinSecondColumnName, parsedQuery.joinSecondRelationName))
    {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    return true;
}

void executeJOIN()
{
    logger.log("executeJOIN");

    // Get tables
    Table *table1 = tableCatalogue.getTable(parsedQuery.joinFirstRelationName);
    Table *table2 = tableCatalogue.getTable(parsedQuery.joinSecondRelationName);

    int colIndex1 = table1->getColumnIndex(parsedQuery.joinFirstColumnName);
    int colIndex2 = table2->getColumnIndex(parsedQuery.joinSecondColumnName);

    // Create result table with columns from both tables
    vector<string> resultColumns = table1->columns;
    resultColumns.insert(resultColumns.end(), table2->columns.begin(), table2->columns.end());

    Table *resultTable = new Table(parsedQuery.joinResultRelationName, resultColumns);
    resultTable->rowCount = 0;
    resultTable->blockCount = 0;
    resultTable->rowsPerBlockCount.clear();

    // Flush any existing pages for this table
    bufferManager.flushTable(resultTable->tableName);

    // Determine outer (build) and inner (probe) relations
    // Conventionally, we use the smaller relation as the build relation
    Table *outerTable, *innerTable;
    int outerColIndex, innerColIndex;

    if (table1->rowCount <= table2->rowCount)
    {
        outerTable = table1;
        innerTable = table2;
        outerColIndex = colIndex1;
        innerColIndex = colIndex2;
    }
    else
    {
        outerTable = table2;
        innerTable = table1;
        outerColIndex = colIndex2;
        innerColIndex = colIndex1;
    }

    // Number of partitions - ideally should be determined based on available memory
    // In Grace Hash Join, B buffers can handle tables up to size B*(B-1)
    const int NUM_PARTITIONS = 10;  // This can be adjusted based on buffer pool size
    
    logger.log("Starting Grace Hash Join with " + to_string(NUM_PARTITIONS) + " partitions");

    // Create temporary partition files
    vector<string> outerPartitionFiles;
    vector<string> innerPartitionFiles;
    vector<int> outerPartitionSizes(NUM_PARTITIONS, 0);
    vector<int> innerPartitionSizes(NUM_PARTITIONS, 0);

    for (int i = 0; i < NUM_PARTITIONS; i++)
    {
        outerPartitionFiles.push_back(outerTable->tableName + "_partition_" + to_string(i));
        innerPartitionFiles.push_back(innerTable->tableName + "_partition_" + to_string(i));
    }

    // ------------------------ PHASE 1: BUILD/PARTITION ------------------------
    logger.log("Phase 1: Partitioning both relations");
    
    // Hash function h1 for partitioning
    auto hashFunction = [NUM_PARTITIONS](int key) -> int {
        return abs(key % NUM_PARTITIONS);
    };
    
    // Partition the outer relation
    {
        vector<vector<vector<int>>> outerBuffers(NUM_PARTITIONS);
        Cursor outerCursor(outerTable->tableName, 0);
        vector<int> row;

        while (!(row = outerCursor.getNext()).empty())
        {
            int hashValue = hashFunction(row[outerColIndex]);
            outerBuffers[hashValue].push_back(row);

            // If partition buffer is full, write to disk
            if (outerBuffers[hashValue].size() >= outerTable->maxRowsPerBlock)
            {
                bufferManager.writePage(outerPartitionFiles[hashValue], outerPartitionSizes[hashValue]++,
                                        outerBuffers[hashValue], outerBuffers[hashValue].size());

                outerBuffers[hashValue].clear();
            }
        }

        // Write remaining buffers to disk
        for (int i = 0; i < NUM_PARTITIONS; i++)
        {
            if (!outerBuffers[i].empty())
            {
                bufferManager.writePage(outerPartitionFiles[i], outerPartitionSizes[i]++,
                                        outerBuffers[i], outerBuffers[i].size());
            }
        }
    }

    // Partition the inner relation
    {
        vector<vector<vector<int>>> innerBuffers(NUM_PARTITIONS);
        Cursor innerCursor(innerTable->tableName, 0);
        vector<int> row;

        while (!(row = innerCursor.getNext()).empty())
        {
            int hashValue = hashFunction(row[innerColIndex]);
            innerBuffers[hashValue].push_back(row);

            // If partition buffer is full, write to disk
            if (innerBuffers[hashValue].size() >= innerTable->maxRowsPerBlock)
            {
                bufferManager.writePage(innerPartitionFiles[hashValue], innerPartitionSizes[hashValue]++,
                                        innerBuffers[hashValue], innerBuffers[hashValue].size());
                innerBuffers[hashValue].clear();
            }
        }

        // Write remaining buffers to disk
        for (int i = 0; i < NUM_PARTITIONS; i++)
        {
            if (!innerBuffers[i].empty())
            {
                bufferManager.writePage(innerPartitionFiles[i], innerPartitionSizes[i]++,
                                        innerBuffers[i], innerBuffers[i].size());
            }
        }
    }

    // Flush all source tables to free up buffer space before probing
    bufferManager.flushTable(outerTable->tableName);
    bufferManager.flushTable(innerTable->tableName);

    // ------------------------ PHASE 2: PROBE ------------------------
    logger.log("Phase 2: Probing partitions");
    
    vector<vector<int>> resultBuffer;
    
    for (int partition = 0; partition < NUM_PARTITIONS; partition++)
    {
        // Skip empty partitions
        if (outerPartitionSizes[partition] == 0 || innerPartitionSizes[partition] == 0)
            continue;
            
        logger.log("Processing partition " + to_string(partition));

        // Build in-memory hash table from outer partition
        unordered_map<int, vector<vector<int>>> hashTable;
        
        // Load all blocks from current outer partition into memory
        for (int blockId = 0; blockId < outerPartitionSizes[partition]; blockId++)
        {
            Page buildPage = bufferManager.getPage(outerPartitionFiles[partition], blockId);
            vector<vector<int>> buildBlock = buildPage.getRows();
            
            for (auto &buildRow : buildBlock)
            {
                // Hash the join key to build the in-memory hash table
                hashTable[buildRow[outerColIndex]].push_back(buildRow);
            }
        }
        
        // Process each block of the inner partition
        for (int blockId = 0; blockId < innerPartitionSizes[partition]; blockId++)
        {
            Page probePage = bufferManager.getPage(innerPartitionFiles[partition], blockId);
            vector<vector<int>> probeBlock = probePage.getRows();

            for (auto &probeRow : probeBlock)
            {
                int probeKey = probeRow[innerColIndex];
                
                // Lookup matching tuples in hash table
                if (hashTable.find(probeKey) != hashTable.end())
                {
                    for (auto &buildRow : hashTable[probeKey])
                    {
                        // Create joined row with proper column ordering
                        vector<int> joinedRow;
                        
                        if (outerTable == table1)
                        {
                            joinedRow = buildRow;
                            joinedRow.insert(joinedRow.end(), probeRow.begin(), probeRow.end());
                        }
                        else
                        {
                            joinedRow = probeRow;
                            joinedRow.insert(joinedRow.end(), buildRow.begin(), buildRow.end());
                        }

                        // Add to result buffer
                        resultBuffer.push_back(joinedRow);
                        resultTable->rowCount++;

                        // Write result buffer if full
                        if (resultBuffer.size() >= resultTable->maxRowsPerBlock)
                        {
                            bufferManager.writePage(resultTable->tableName, resultTable->blockCount,
                                                    resultBuffer, resultBuffer.size());
                            resultTable->rowsPerBlockCount.push_back(resultBuffer.size());
                            resultTable->blockCount++;
                            resultBuffer.clear();
                        }
                    }
                }
            }
        }
    }

    // Write any remaining results
    if (!resultBuffer.empty())
    {
        bufferManager.writePage(resultTable->tableName, resultTable->blockCount,
                            resultBuffer, resultBuffer.size());
        resultTable->rowsPerBlockCount.push_back(resultBuffer.size());
        resultTable->blockCount++;
    }
    
    // Ensure result table is fully written before deletion of partitions
    bufferManager.flushTable(resultTable->tableName);
    
    // Clean up temporary partition files
    for (int i = 0; i < NUM_PARTITIONS; i++)
    {
        for(int j = 0; j < outerPartitionSizes[i]; j++)
        {
            bufferManager.deleteFile(outerPartitionFiles[i], j);
        }
        for(int j = 0; j < innerPartitionSizes[i]; j++)
        {
            bufferManager.deleteFile(innerPartitionFiles[i], j);
        }
    }

    // Final flush to ensure all metadata and data is written
    bufferManager.flushTable(resultTable->tableName);

    // Insert into catalogue after all data is written
    tableCatalogue.insertTable(resultTable);

    logger.log("JOIN operation completed successfully. Result: " + parsedQuery.joinResultRelationName);
}
