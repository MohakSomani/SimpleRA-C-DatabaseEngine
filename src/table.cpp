#include "global.h"
#include "externalSort.h" // Add this include for ExternalSort class
#include <algorithm>  // for std::sort

/**
 * @brief Construct a new Table:: Table object
 *
 */
Table::Table()
{
    logger.log("Table::Table"); 
}

/**
 * @brief Construct a new Table:: Table object used in the case where the data
 * file is available and LOAD command has been called. This command should be
 * followed by calling the load function;
 *
 * @param tableName 
 */
Table::Table(string tableName)
{
    logger.log("Table::Table");
    this->sourceFileName = "../data/" + tableName + ".csv";
    this->tableName = tableName;
}

/**
 * @brief Construct a new Table:: Table object used when an assignment command
 * is encountered. To create the table object both the table name and the
 * columns the table holds should be specified.
 *
 * @param tableName 
 * @param columns 
 */
Table::Table(string tableName, vector<string> columns)
{
    logger.log("Table::Table");
    this->sourceFileName = "../data/temp/" + tableName + ".csv";
    this->tableName = tableName;
    this->columns = columns;
    this->columnCount = columns.size();
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * columnCount));
    this->writeRow<string>(columns);
    this->distinctValuesPerColumnCount = vector<uint>(this->columnCount, 0);
    this->distinctValuesInColumns = vector<unordered_set<int>>(this->columnCount);
}

/**
 * @brief The load function is used when the LOAD command is encountered. It
 * reads data from the source file, splits it into blocks and updates table
 * statistics.
 *
 * @return true if the table has been successfully loaded 
 * @return false if an error occurred 
 */
bool Table::load() {
    logger.log("Table::load");
    cout << "Loading table: " << this->tableName << endl;
    // DEBUG: reset metadata and index state before loading
    this->blockCount = 0;
    this->rowCount = 0;
    this->rowsPerBlockCount.clear();
    // Clear previous column and index metadata
    this->columns.clear();
    this->indexedColumns.clear();
    this->indexingStrategies.clear();
    this->indexMetadataMap.clear();
    // cout << "[DEBUG load] Reset blockCount, rowCount, cleared columns and indexes" << endl;

    fstream fin(this->sourceFileName, ios::in);
    string line;
    if (getline(fin, line))
    {
        // cout << "[DEBUG load] Read header line: " << line << endl;
        fin.close();
        if (this->extractColumnNames(line))
        {
            // cout << "[DEBUG load] Extracted columns:";
            // for (auto &c : this->columns) cout << " " << c;
            // cout << endl;
            if (this->blockify())
            {
                // cout << "[DEBUG load] After blockify: blockCount=" << this->blockCount
                //      << ", rowCount=" << this->rowCount << endl;
                return true;
            }
        }

    }
    fin.close();    
    return false;
}

/**
 * @brief Function extracts column names from the header line of the .csv data
 * file. 
 *
 * @param line 
 * @return true if column names successfully extracted (i.e. no column name
 * repeats)
 * @return false otherwise
 */
bool Table::extractColumnNames(string firstLine)
{
    logger.log("Table::extractColumnNames");
    // Clear any existing column names before parsing header
    this->columns.clear();
    unordered_set<string> columnNames;
    string word;
    stringstream s(firstLine);
    while (getline(s, word, ','))
    {
        word.erase(std::remove_if(word.begin(), word.end(), ::isspace), word.end());
        if (columnNames.count(word))
            return false;
        columnNames.insert(word);
        this->columns.emplace_back(word);
    }
    this->columnCount = this->columns.size();
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * this->columnCount));
    this->distinctValuesPerColumnCount = vector<uint>(this->columnCount, 0);
    this->distinctValuesInColumns = vector<unordered_set<int>>(this->columnCount);

    return true;
}

/**
 * @brief This function splits all the rows and stores them in multiple files of
 * one block size. 
 *
 * @return true if successfully blockified
 * @return false otherwise
 */
bool Table::blockify()
{
    logger.log("Table::blockify");
    ifstream fin(this->sourceFileName, ios::in);
    string line, word;
    vector<int> row(this->columnCount, 0);
    vector<vector<int>> rowsInPage(this->maxRowsPerBlock, row);
    int pageCounter = 0;
    unordered_set<int> dummy;
    dummy.clear();
    this->distinctValuesInColumns.assign(this->columnCount, dummy);
    this->distinctValuesPerColumnCount.assign(this->columnCount, 0);
    getline(fin, line);
    while (getline(fin, line))
    {
        stringstream s(line);
        for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
        {
            if (!getline(s, word, ','))
                return false;
            row[columnCounter] = stoi(word);
            rowsInPage[pageCounter][columnCounter] = row[columnCounter];
        }
        pageCounter++;
        this->updateStatistics(row);
        if (pageCounter == this->maxRowsPerBlock)
        {
            bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
            this->blockCount++;
            this->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }
    if (pageCounter)
    {
        bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
        this->blockCount++;
        this->rowsPerBlockCount.emplace_back(pageCounter);
        pageCounter = 0;
    }

    if (this->rowCount == 0)
        return false;
    
    return true;
}

/**
 * @brief Given a row of values, this function will update the statistics it
 * stores i.e. it updates the number of rows that are present in the column and
 * the number of distinct values present in each column. These statistics are to
 * be used during optimisation.
 *
 * @param row 
 */
void Table::updateStatistics(vector<int> row)
{
    this->rowCount++;
    // cout << "Updat size: " << this->distinctValuesInColumns.size() << endl;
    // cout << "update count: " << this->distinctValuesPerColumnCount.size() << endl;
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        // cout << "Column: " << columnCounter << " Value: " << row[columnCounter] << endl;
        if (!this->distinctValuesInColumns[columnCounter].count(row[columnCounter]))
        {
            this->distinctValuesInColumns[columnCounter].insert(row[columnCounter]);
            this->distinctValuesPerColumnCount[columnCounter]++;
            // cout << "Distinct Value: " << row[columnCounter] << endl;
            // cout << "Distinct Count: " << this->distinctValuesPerColumnCount[columnCounter] << endl;
        }
    }
}

/**
 * @brief Checks if the given column is present in this table.
 *
 * @param columnName 
 * @return true 
 * @return false 
 */
bool Table::isColumn(string columnName)
{
    logger.log("Table::isColumn");
    for (auto col : this->columns)
    {
        if (col == columnName)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Renames the column indicated by fromColumnName to toColumnName. It is
 * assumed that checks such as the existence of fromColumnName and the non prior
 * existence of toColumnName are done.
 *
 * @param fromColumnName 
 * @param toColumnName 
 */
void Table::renameColumn(string fromColumnName, string toColumnName)
{
    logger.log("Table::renameColumn");
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        if (columns[columnCounter] == fromColumnName)
        {
            columns[columnCounter] = toColumnName;
            break;
        }
    }
    return;
}

/**
 * @brief Function prints the first few rows of the table. If the table contains
 * more rows than PRINT_COUNT, exactly PRINT_COUNT rows are printed, else all
 * the rows are printed.
 *
 */
void Table::print()
{
    logger.log("Table::print");
    uint count = min((long long)PRINT_COUNT, this->rowCount);

    //print headings
    this->writeRow(this->columns, cout);

    Cursor cursor(this->tableName, 0);
    vector<int> row;
    for (int rowCounter = 0; rowCounter < count; rowCounter++)
    {
        row = cursor.getNext();
        this->writeRow(row, cout);
    }
    printRowCount(this->rowCount);
}



/**
 * @brief This function returns one row of the table using the cursor object. It
 * returns an empty row is all rows have been read.
 *
 * @param cursor 
 * @return vector<int> 
 */
void Table::getNextPage(Cursor *cursor)
{
    logger.log("Table::getNext");

        if (cursor->pageIndex < this->blockCount - 1)
        {
            cursor->nextPage(cursor->pageIndex+1);
        }
}



/**
 * @brief called when EXPORT command is invoked to move source file to "data"
 * folder.
 *
 */
void Table::makePermanent()
{
    logger.log("Table::makePermanent");
    if(!this->isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
    string newSourceFile = "../data/" + this->tableName + ".csv";
    ofstream fout(newSourceFile, ios::out);

    //print headings
    this->writeRow(this->columns, fout);

    Cursor cursor(this->tableName, 0);
    vector<int> row;
    for (int rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
    {
        row = cursor.getNext();
        this->writeRow(row, fout);
    }
    fout.close();
}

/**
 * @brief Function to check if table is already exported
 *
 * @return true if exported
 * @return false otherwise
 */
bool Table::isPermanent()
{
    logger.log("Table::isPermanent");
    if (this->sourceFileName == "../data/" + this->tableName + ".csv")
    return true;
    return false;
}

/**
 * @brief The unload function removes the table from the database by deleting
 * all temporary files created as part of this table
 *
 */
void Table::unload(){
    logger.log("Table::~unload");
    for (int pageCounter = 0; pageCounter < this->blockCount; pageCounter++)
        bufferManager.deleteFile(this->tableName, pageCounter);
    if (!isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
}

/**
 * @brief Function that returns a cursor that reads rows from this table
 * 
 * @return Cursor 
 */
Cursor Table::getCursor()
{
    logger.log("Table::getCursor");
    Cursor cursor(this->tableName, 0);
    return cursor;
}
/**
 * @brief Function that returns the index of column indicated by columnName
 * 
 * @param columnName 
 * @return int 
 */
int Table::getColumnIndex(string columnName)
{
    logger.log("Table::getColumnIndex");
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        if (this->columns[columnCounter] == columnName)
            return columnCounter;
    }
    // Add a default return at the end for when column is not found
    return -1;
}

/**
 * @brief Sorts the table using external sort with K-way merge algorithm
 * 
 * @param columnNames List of columns to sort by
 * @param sortingOrder List of sorting orders (ASC/DESC) for each column
 * @return true if sort was successful, false otherwise
 */
bool Table::sort(vector<string> columnNames, vector<SortingOrder> sortingOrder) {
    logger.log("Table::sort");
    
    // Call the ExternalSort utility to perform sorting
    bool success = ExternalSort::sortTable(this->tableName, columnNames, sortingOrder);
    
    if (!success) {
        return false;
    }

    // Table has been sorted in-place
    return true;
}

bool Table::orderBy(string resultTableName, string columnName, SortingOrder sortingOrder) {
    logger.log("Table::orderBy");

    // Call External Sort utility to perform sorting
    bool success = ExternalSort::orderBy(this->tableName, columnName, sortingOrder, resultTableName);

    if (!success) {
        return false;
    }

    // Table has been ordered in result
    return true;
}

/**
 * @brief Loads sorted data from a file back into the table
 * 
 * @param fileName File containing sorted data
 * @return true if load was successful
 */
bool Table::loadSortedData(string fileName) {
    logger.log("Table::loadSortedData");
    
    ifstream sortedFile(fileName, ios::binary);
    if (!sortedFile) {
        return false;
    }
    
    // Flush outdated pages from the buffer manager
    bufferManager.flushTable(this->tableName);

    // Read number of rows and columns
    int rowCount, colCount;
    sortedFile.read((char*)&rowCount, sizeof(int));
    sortedFile.read((char*)&colCount, sizeof(int));
    
    // Clear current data
    for (int pageCounter = 0; pageCounter < this->blockCount; pageCounter++) {
        bufferManager.deleteFile(this->tableName, pageCounter);
    }
    
    // Reset table statistics
    this->blockCount = 0;
    this->rowCount = 0;
    this->rowsPerBlockCount.clear();
    
    // Read sorted data and write to new pages
    int pageCounter = 0;
    vector<int> row(this->columnCount, 0);
    vector<vector<int>> rowsInPage(this->maxRowsPerBlock, row);
    
    for (int i = 0; i < rowCount; i++) {
        // Read a row
        for (int j = 0; j < this->columnCount; j++) {
            sortedFile.read((char*)&row[j], sizeof(int));
            rowsInPage[pageCounter][j] = row[j];
        }
        
        pageCounter++;
        this->rowCount++;
        
        // When page is full, write it out
        if (pageCounter == this->maxRowsPerBlock) {
            bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
            this->blockCount++;
            this->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }
    
    // Write the last page if it contains any rows
    if (pageCounter > 0) {
        bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
        this->blockCount++;
        this->rowsPerBlockCount.emplace_back(pageCounter);
    }
    
    sortedFile.close();
    remove(fileName.c_str());
    return true;
}

/**
 * @brief Creates an index on the specified column using the given strategy
 * 
 * @param columnName Name of the column to index
 * @param strategy Indexing strategy (BTREE, HASH, NOTHING)
 * @return true if index creation was successful, false otherwise
 */
bool Table::createIndex(string columnName, IndexingStrategy strategy) {
    if (!isColumn(columnName)) {
        cout << "Column " + columnName + " does not exist" << endl;
        return false;
    }

    // Check if this column is already indexed
    if (indexedColumns.count(columnName) && indexedColumns[columnName]) {
        cout << "Column " + columnName + " is already indexed" << endl;
        return false;
    }

    // Set tracking information for this column
    indexedColumns[columnName] = true;
    indexingStrategies[columnName] = strategy;

    // Initialize index metadata
    IndexMetadata metadata;
    metadata.columnName = columnName;
    metadata.strategy = strategy;
    // Store index in temp folder for both loaded and temp tables
    metadata.indexFileName = "../data/temp/" + this->tableName + "_" + columnName + "_index";
    metadata.totalPages = 0;
    metadata.rootPage = 0;
    metadata.numBuckets = 0;

    // Remove stale index files (old pages and metadata)
    std::remove((metadata.indexFileName + "_meta.txt").c_str());
    std::remove((metadata.indexFileName + "_0").c_str());
    
    // Store the metadata
    indexMetadataMap[columnName] = metadata;
    
    bool success = false;
    switch (strategy) {
        case BTREE:
            success = createBTreeIndex(columnName);
            break;
        case HASH:
            success = createHashIndex(columnName);
            break;
        case NOTHING:
            success = true;
            break;
    }

    if (success) {
        saveIndexMetadata(columnName);
    } else {
        // Cleanup on failure
        indexedColumns.erase(columnName);
        indexingStrategies.erase(columnName);
        indexMetadataMap.erase(columnName);
    }
    return success;
}

/**
 * @brief Creates a B-tree index on the specified column
 * 
 * @param columnName Name of the column to index
 * @return true if index creation was successful, false otherwise
 */
bool Table::createBTreeIndex(string columnName) {
    logger.log("Table::createBTreeIndex");
    int columnIndex = getColumnIndex(columnName);
    if (columnIndex == -1) return false;
    auto &meta = indexMetadataMap[columnName];
    meta.rootPage = 0;
    meta.totalPages = 0;

    // Collect all key entries
    vector<pair<int, pair<int, int>>> entries;
    Cursor cursor = this->getCursor();
    vector<int> row;
    while (!(row = cursor.getNext()).empty()) {
        int block = cursor.pageIndex;
        int offset = cursor.pagePointer - 1;
        entries.emplace_back(row[columnIndex], make_pair(block, offset));
    }
    // Sort entries by key
    std::sort(entries.begin(), entries.end(),
              [](const auto &a, const auto &b){ return a.first < b.first; });

    // Paginate entries into B-tree leaf pages
    IndexPage pagePrototype;
    int perPage = pagePrototype.getMaxEntries();
    for (size_t i = 0; i < entries.size(); i += perPage) {
        IndexPage page;
        size_t end = min(i + perPage, entries.size());
        for (size_t j = i; j < end; ++j) {
            page.insertEntry(entries[j].first,
                             entries[j].second.first,
                             entries[j].second.second);
        }
        // Link previous page
        if (meta.totalPages > 0) {
            IndexPage prev = loadIndexPage(meta.totalPages - 1, columnName);
            prev.setNextPage(meta.totalPages);
            saveIndexPage(prev, meta.totalPages - 1, columnName);
        }
        saveIndexPage(page, meta.totalPages, columnName);
        meta.totalPages++;
    }
    return true;
}

/**
 * @brief Creates a hash index on the specified column
 * 
 * @param columnName Name of the column to index
 * @return true if index creation was successful, false otherwise
 */
bool Table::createHashIndex(string columnName) {
    logger.log("Table::createHashIndex");   
    int columnIndex = getColumnIndex(columnName);
    IndexMetadata& metadata = indexMetadataMap[columnName];
    metadata.numBuckets = max(1, (int)(this->rowCount / 100));
    metadata.totalPages = metadata.numBuckets;
    
    vector<IndexPage> buckets(metadata.numBuckets);
    
    Cursor cursor = this->getCursor();
    vector<int> row = cursor.getNext();
    
    while (!row.empty()) {
        int key = row[columnIndex];
        int bucketId = calculateHashBucket(key, metadata.numBuckets);
        
        if (buckets[bucketId].isFull()) {
            // Create overflow page
            int newPageNum = metadata.totalPages++;
            saveIndexPage(buckets[bucketId], bucketId, columnName);
            buckets[bucketId].clear();
            buckets[bucketId].setNextPage(newPageNum);
        }
        
        // Use pagePointer-1 as offset (cursor.getNext increments pagePointer)
        int offset = cursor.pagePointer - 1;
        buckets[bucketId].insertEntry(key, cursor.pageIndex, offset);
        row = cursor.getNext();
    }
    
    // Save all buckets
    for (int i = 0; i < metadata.numBuckets; i++) {
        if (!buckets[i].getEntries().empty()) {
            saveIndexPage(buckets[i], i, columnName);
        }
    }
    
    return true;
}

/**
 * @brief Searches the index for a given key
 * 
 * @param key Key to search for
 * @param columnName Name of the column to search in
 * @return Pair of block and offset if key is found, otherwise {-1, -1}
 */
pair<int, int> Table::searchInIndex(int key, string columnName) {
    logger.log("Table::searchInIndex");
    if (!indexedColumns.count(columnName) || !indexedColumns[columnName]) {
        return {-1, -1};
    }
    
    IndexMetadata& metadata = indexMetadataMap[columnName];
    IndexingStrategy strategy = indexingStrategies[columnName];
    
    switch (strategy) {
        case BTREE: {
            // Search through B-tree pages
            int currentPage = metadata.rootPage;
            while (currentPage != -1) {
                IndexPage page = loadIndexPage(currentPage, columnName);
                auto result = page.findEntry(key);
                if (result.first != -1) {
                    return result;
                }
                currentPage = page.getNextPage();
            }
            break;
        }
        case HASH: {
            int bucketId = calculateHashBucket(key, metadata.numBuckets);
            int currentPage = bucketId;
            
            while (currentPage != -1) {
                IndexPage page = loadIndexPage(currentPage, columnName);
                auto result = page.findEntry(key);
                if (result.first != -1) {
                    return result;
                }
                currentPage = page.getNextPage();
            }
            break;
        }
        default:
            break;
    }
    return {-1, -1};
}

/**
 * @brief Searches the index for a range of keys
 * 
 * @param lower_val Lower bound of the range
 * @param higher_val Upper bound of the range
 */
pair<int, int> Table::searchInIndex(int lower_val, int higher_val, string columnName)
{
    logger.log("Table::searchInIndex");
    if (!indexedColumns.count(columnName) || !indexedColumns[columnName]) {
        return {-1, -1};
    }
    
    IndexMetadata& metadata = indexMetadataMap[columnName];
    IndexingStrategy strategy = indexingStrategies[columnName];
    
    switch (strategy) {
        case BTREE: {
            // Search through B-tree pages
            int currentPage = metadata.rootPage;
            while (currentPage != -1) {
                IndexPage page = loadIndexPage(currentPage, columnName);
                auto result = page.findRange(lower_val, higher_val);
                if (result.first != -1) {
                    return result;
                }
                currentPage = page.getNextPage();
            }
            break;
        }
        case HASH: {
            int bucketId = calculateHashBucket(lower_val, metadata.numBuckets);
            int currentPage = bucketId;
            
            while (currentPage != -1) {
                IndexPage page = loadIndexPage(currentPage, columnName);
                auto result = page.findRange(lower_val, higher_val);
                if (result.first != -1) {
                    return result;
                }
                currentPage = page.getNextPage();
            }
            break;
        }
        default:
            break;
    }
    return {-1, -1};
}

/**
 * @brief Writes an index page to a file
 * 
 * @param page IndexPage object to write
 * @param pageNum Page number to write to
 * @param columnName Name of the column
 */
void Table::saveIndexPage(IndexPage& page, int pageNum, string columnName) {
    logger.log("Table::saveIndexPage");
    IndexMetadata& metadata = indexMetadataMap[columnName];
    bufferManager.writeIndexPage(metadata.indexFileName, pageNum, page.getEntries(), page.getNextPage());
}

/**
 * @brief Reads an index page from a file
 * 
 * @param pageNum Page number to read from
 * @param columnName Name of the column
 * @return IndexPage object
 */
IndexPage Table::loadIndexPage(int pageNum, string columnName) {
    logger.log("Table::loadIndexPage");
    IndexPage page;
    auto &meta = indexMetadataMap[columnName];
    // Read binary index page directly
    page.readPage(meta.indexFileName, pageNum);
    // cout << "[DEBUG] Loaded index page " << pageNum << " (" << page.getEntries().size() << " entries)" << endl;
    return page;
}

/**
 * @brief Calculates the hash bucket for a given key
 * 
 * @param key Key to calculate the bucket for
 * @param numBuckets Number of buckets
 * @return Bucket ID
 */
int Table::calculateHashBucket(int key, int numBuckets) const {
    logger.log("Table::calculateHashBucket");
    return abs(key) % numBuckets;
}

/**
 * @brief Loads index metadata from a file
 */
void Table::loadIndexMetadata(string columnName) {
    logger.log("Table::loadIndexMetadata");
    if (!indexedColumns.count(columnName) || !indexedColumns[columnName]) return;
    
    auto &meta = indexMetadataMap[columnName];
    string metaFile = meta.indexFileName + "_meta.txt";
    ifstream fin(metaFile);
    if (!fin.is_open()) return;
    
    string line;
    getline(fin, line); meta.columnName    = line.substr(line.find(':')+1);
    getline(fin, line);
    {
        auto v = line.substr(line.find(':')+1);
        meta.strategy = (v.find("BTREE") != string::npos ? BTREE : HASH);
    }
    getline(fin, line); meta.numBuckets    = stoi(line.substr(line.find(':')+1));
    getline(fin, line); meta.rootPage      = stoi(line.substr(line.find(':')+1));
    getline(fin, line); meta.totalPages    = stoi(line.substr(line.find(':')+1));
    getline(fin, line); meta.indexFileName = line.substr(line.find(':')+1);
    fin.close();
}

/**
 * @brief Saves index metadata to a file
 */
void Table::saveIndexMetadata(string columnName) {
    logger.log("Table::saveIndexMetadata");
    if (!indexedColumns.count(columnName) || !indexedColumns[columnName]) return;
    
    auto &meta = indexMetadataMap[columnName];
    string metaFile = meta.indexFileName + "_meta.txt";
    ofstream fout(metaFile);
    fout << "columnName: " << meta.columnName    << "\n";
    fout << "strategy:   " << (meta.strategy == BTREE ? "BTREE" : "HASH") << "\n";
    fout << "numBuckets: " << meta.numBuckets    << "\n";
    fout << "rootPage:   " << meta.rootPage      << "\n";
    fout << "totalPages: " << meta.totalPages    << "\n";
    fout << "indexFile:  " << meta.indexFileName << "\n";
    fout.close();
}

/**
 * @brief Drops the index on the specified column
 * 
 * @param columnName Name of the column to drop index from
 * @return true if index was successfully dropped, false otherwise
 */
bool Table::dropIndex(string columnName) {
    logger.log("Table::dropIndex");
    if (!indexedColumns.count(columnName) || !indexedColumns[columnName]) {
        return false;
    }
    
    IndexMetadata& metadata = indexMetadataMap[columnName];
    
    // Remove all index pages and flush from buffer
    for (int i = 0; i < metadata.totalPages; i++) {
        bufferManager.deleteIndexFile(metadata.indexFileName, i);
    }
    
    // Remove metadata file
    string metaFile = metadata.indexFileName + "_meta.txt";
    bufferManager.deleteFile(metaFile);
    
    // Flush any remaining index pages from buffer
    bufferManager.flushIndexPages(metadata.indexFileName);
    
    // Remove this column from our tracking structures
    indexedColumns.erase(columnName);
    indexingStrategies.erase(columnName);
    indexMetadataMap.erase(columnName);
    
    return true;
}

/**
 * @brief Drops all indexes on the table
 * 
 * @return true if all indexes were successfully dropped, false otherwise
 */
bool Table::dropAllIndexes() {
    logger.log("Table::dropAllIndexes");
    bool success = true;
    vector<string> columns;
    
    // Collect all indexed columns
    for (auto& pair : indexedColumns) {
        if (pair.second) {
            columns.push_back(pair.first);
        }
    }
    
    // Drop each index
    for (const string& column : columns) {
        success = dropIndex(column) && success;
    }
    
    return success;
}

/**
 * @brief Insert a new row into the table and update all indexes
 * 
 * @param row Vector of values to insert
 * @return true if insertion was successful
 */
bool Table::insertRow(const vector<int>& row) {
    logger.log("Table::insertRow");

    if (row.size() != this->columnCount) {
        return false;
    }

    // If last block is full or no blocks exist, create new block
    if (this->blockCount == 0 || 
        this->rowsPerBlockCount[this->blockCount - 1] >= this->maxRowsPerBlock) {
            
        vector<vector<int>> newPage(this->maxRowsPerBlock, vector<int>(this->columnCount));
        newPage[0] = row;
        bufferManager.writePage(this->tableName, this->blockCount, newPage, 1);
        this->blockCount++;
        this->rowsPerBlockCount.push_back(1);
    } else {
        // Add to existing last block
        Page lastPage = bufferManager.getPage(this->tableName, this->blockCount - 1);
        vector<vector<int>> rows = lastPage.getRows();
        int currentRows = this->rowsPerBlockCount[this->blockCount - 1];
        rows[currentRows] = row;
        bufferManager.writePage(this->tableName, this->blockCount - 1, rows, currentRows + 1);        
        
        this->rowsPerBlockCount[this->blockCount - 1]++;
    }
    // Update table statistics
    this->updateStatistics(row);

    // Update all indexes
    for (const auto& indexPair : this->indexedColumns) {
        if (indexPair.second) { // If column is indexed
            string columnName = indexPair.first;
            int columnIndex = this->getColumnIndex(columnName);
            if (columnIndex != -1) {
                int key = row[columnIndex];
                int blockNum = this->blockCount - 1;
                int offset = this->rowsPerBlockCount[blockNum] - 1;

                // Create or update index entry
                IndexPage indexPage;
                IndexMetadata& metadata = indexMetadataMap[columnName];

                if (metadata.totalPages == 0) {
                    // First entry in index
                    indexPage.insertEntry(key, blockNum, offset);
                    saveIndexPage(indexPage, 0, columnName);
                    metadata.totalPages = 1;
                } else {
                    // Find appropriate page based on indexing strategy
                    int targetPage;
                    if (indexingStrategies[columnName] == HASH) {
                        targetPage = calculateHashBucket(key, metadata.numBuckets);
                    } else { // BTREE or default
                        targetPage = metadata.rootPage;
                    }

                    indexPage = loadIndexPage(targetPage, columnName);
                    if (indexPage.isFull()) {
                        // Create new page
                        IndexPage newPage;
                        newPage.insertEntry(key, blockNum, offset);
                        newPage.setNextPage(indexPage.getNextPage());
                        indexPage.setNextPage(metadata.totalPages);
                        
                        saveIndexPage(indexPage, targetPage, columnName);
                        saveIndexPage(newPage, metadata.totalPages, columnName);
                        metadata.totalPages++;
                    } else {
                        indexPage.insertEntry(key, blockNum, offset);
                        saveIndexPage(indexPage, targetPage, columnName);
                    }
                }

                // Save updated metadata
                saveIndexMetadata(columnName);
            }
        }
    }

    return true;
}

bool Table::updateRow(vector<int>& row, int pageIndex, int rowIndex) {
    logger.log("Table::updateRow");
    
    if (pageIndex >= this->blockCount) {
        return false;
    }

    // Load the page that contains the row
    Page page = bufferManager.getPage(this->tableName, pageIndex);
    vector<vector<int>> rows = page.getRows();
    
    if (rowIndex >= rows.size()) {
        return false;
    }

    // Update the row in memory
    rows[rowIndex] = row;

    // Write back to disk
    bufferManager.writePage(this->tableName, pageIndex, rows, rows.size());
    
    // Update statistics for the table
    this->updateStatistics(row);

    // Update any indexes if they exist
    for (const auto &idx : this->indexedColumns) {
        if (idx.second) {
            const string &columnName = idx.first;
            int columnIndex = this->getColumnIndex(columnName);
            int key = row[columnIndex];
            pair<int, int> location = make_pair(pageIndex, rowIndex);
            IndexPage indexPage = this->loadIndexPage(0, columnName);
            indexPage.updateEntry(key, location);
            this->saveIndexPage(indexPage, 0, columnName);
        }
    }

    return true;
}

/**
 * @brief Helper to print the current status of all indexes on a relation
 *  
 * @param column
 * 
 */
void Table::printIndex(const string column)
{
    logger.log("Table::printIndex");
    if (indexedColumns.count(column) && indexedColumns[column]) {
        IndexMetadata& metadata = indexMetadataMap[column];
        cout << "Index on column " << column << " using strategy " 
             << (metadata.strategy == BTREE ? "B-Tree" : "Hash") << endl;
        cout << "Total Pages: " << metadata.totalPages << endl;
        cout << "Root Page: " << metadata.rootPage << endl;
        cout << "Index File Name: " << metadata.indexFileName << endl;
    } else {
        cout << "No index found on column " << column << endl;
    }
    cout << "----------------------------------------" << endl;

    // Retrive all data in the column using index and print it in a stcutred manner
    // reflecting structure of the indexes
    
    IndexingStrategy strat = indexingStrategies[column];
    if(strat == BTREE){
        // print the data in BTREE in a tree format
        printBTree(column);

    }
    else if(strat == HASH){
        // print data in HASH index in a table format
    }
    else{
        cout << "Bad Strategy Shouldn't have used this one" << endl;
    }    

}

/**
 * @brief Print out the entire B‑tree for column `columnName`
 * 
 * @param columnName Name of the column
 */
void Table::printBTree(string columnName) {
    // only for a BTREE index
    auto it = indexMetadataMap.find(columnName);
    if (it == indexMetadataMap.end() ||
        it->second.strategy != BTREE) {
        cout << "No B‑tree on column '" << columnName << "'\n";
        return;
    }
    const auto &meta = it->second;
    cout << "=== B‑Tree dump for " << tableName 
         << "." << columnName << " ===\n";
    // walk pages from root (assumes pages are laid out linearly)
    for (int pg = meta.rootPage; pg < meta.totalPages; ++pg) {
        IndexPage page = const_cast<Table*>(this)
                             ->loadIndexPage(pg, columnName);
        cout << "Page " << pg
             << "  next=" << page.getNextPage() 
             << "  entries=" << page.getEntries().size() << "\n";
        for (auto &e : page.getEntries()) {
            cout << "   key=" << e.first
                 << " -> (block="<< e.second.first
                 << ",off="<< e.second.second << ")\n";
        }
    }
    cout << "=== end B‑Tree dump ===\n";
}


