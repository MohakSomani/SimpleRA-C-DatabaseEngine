#ifndef TABLE_H
#define TABLE_H

#include "cursor.h"
#include "indexPage.h"

enum IndexingStrategy {
    BTREE,
    HASH,
    NOTHING
};

enum SortingOrder {
    SORT_ASC,
    SORT_DESC
};

// Index metadata structure
struct IndexMetadata {
    string columnName;
    IndexingStrategy strategy;
    int numBuckets;  // For hash index
    int rootPage;    // For B-tree index
    string indexFileName;
    int totalPages;  // Total number of index pages
};

class Table {
    
    public:
    string sourceFileName = "";
    string tableName = "";
    vector<string> columns;
    vector<uint> distinctValuesPerColumnCount;
    vector<uint> rowsPerBlockCount;
    uint columnCount = 0;
    long long int rowCount = 0;
    uint blockCount = 0;
    uint maxRowsPerBlock = 0;
    vector<unordered_set<int>> distinctValuesInColumns;
    
    // Index related members
    unordered_map<string, bool> indexedColumns;  // column -> has_index
    unordered_map<string, IndexingStrategy> indexingStrategies;  // column -> strategy
    unordered_map<string, IndexMetadata> indexMetadataMap;  // column -> metadata
    
    Table();
    Table(string tableName);
    Table(string tableName, vector<string> columns);
    
    // Core table operations
    bool load();
    void print();
    void makePermanent();
    bool isPermanent();
    void unload();
    Cursor getCursor();
    void getNextPage(Cursor *cursor);
    
    // Column operations
    bool isColumn(string columnName);
    void renameColumn(string fromColumnName, string toColumnName);
    int getColumnIndex(string columnName);
    bool extractColumnNames(string firstLine);
    
    // Data management
    bool blockify();
    void updateStatistics(vector<int> row);
    
    // Sort operations
    bool sort(vector<string> columnNames, vector<SortingOrder> sortingOrder);
    bool orderBy(string resultTableName, string columnName, SortingOrder sortingOrder);
    bool loadSortedData(string fileName);
    
    // Index operations
    bool insertRow(const vector<int>& row);
    bool createIndex(string columnName, IndexingStrategy strategy);
    bool dropIndex(string columnName);
    bool dropAllIndexes();
    pair<int, int> searchInIndex(int key, string columnName);
    pair<int, int> searchInIndex(int lower_val, int higher_val, string columnName);

    void printIndex(const string column);
    void printBTree(string columnName);
    
    // Template functions moved from .cpp to .h
    template <typename T>
    void writeRow(vector<T> row, ostream &fout) {
        logger.log("Table::writeRow");
        for (int columnCounter = 0; columnCounter < row.size(); columnCounter++) {
            if (columnCounter != 0)
                fout << ", ";
            fout << row[columnCounter];
        }
        fout << endl;
    }
    
    template <typename T>
    void writeRow(vector<T> row) {
        logger.log("Table::writeRow");
        ofstream fout(this->sourceFileName, ios::app);
        this->writeRow(row, fout);
        fout.close();
    }
    
public:
    // Expose index page loader for search optimization
    IndexPage loadIndexPage(int pageNum, string columnName);

    // Update operations
    bool updateRow(vector<int>& row, int pageIndex, int rowIndex);

private:
    // Index helper methods
    bool createBTreeIndex(string columnName);
    bool createHashIndex(string columnName);
    void saveIndexPage(IndexPage& page, int pageNum, string columnName);
    int calculateHashBucket(int key, int numBuckets) const;
    void loadIndexMetadata(string columnName);
    void saveIndexMetadata(string columnName);
};

#endif
