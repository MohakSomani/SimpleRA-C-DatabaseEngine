#ifndef INDEX_PAGE_H
#define INDEX_PAGE_H

class IndexPage {
    vector<pair<int, pair<int, int>>> entries;  // key -> (block, offset)
    int nextPage;
    int maxEntries;

public:
    IndexPage();
    void insertEntry(int key, int block, int offset);
    pair<int, int> findEntry(int key);
    bool isFull();
    vector<pair<int, pair<int, int>>>& getEntries();
    void setNextPage(int pageNum);
    int getNextPage();
    int getMaxEntries() const;  
    // Allow querying max entries per page
    void clear();
    
    // Serialization methods
    void writePage(string indexFileName, int pageNum);
    void readPage(string indexFileName, int pageNum);
    void updateEntry(int key, pair<int, int> location);

    pair<int, int> findRange(int lower_val, int higher_val);
    
private:
    void calculateMaxEntries();
};

#endif // INDEX_PAGE_H