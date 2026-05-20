#include "global.h"
#include "indexPage.h"

IndexPage::IndexPage() {
    nextPage = -1;
    calculateMaxEntries();
    clear();
}

void IndexPage::calculateMaxEntries() {
    // Calculate how many entries can fit in one block (BLOCK_SIZE in KB)
    int entrySize = sizeof(int) * 3;
    int blockBytes = static_cast<int>(BLOCK_SIZE * 1000);
    // Leave space for nextPage pointer
    maxEntries = (blockBytes - sizeof(int)) / entrySize;
    // Ensure at least one entry per page to avoid infinite loops
    if (maxEntries <= 0) maxEntries = 1;
}

void IndexPage::insertEntry(int key, int block, int offset) {
    if (!isFull()) {
        entries.push_back({key, {block, offset}});
        // Keep entries sorted by key for B-tree pages
        sort(entries.begin(), entries.end());
    }
}

pair<int, int> IndexPage::findEntry(int key) {
    for (const auto& entry : entries) {
        if (entry.first == key) {
            return entry.second;
        }
    }
    return {-1, -1};
}

bool IndexPage::isFull() {
    return entries.size() >= maxEntries;
}

vector<pair<int, pair<int, int>>>& IndexPage::getEntries() {
    return entries;
}

void IndexPage::setNextPage(int pageNum) {
    nextPage = pageNum;
}

int IndexPage::getNextPage() {
    return nextPage;
}

void IndexPage::clear() {
    entries.clear();
    nextPage = -1;
}

void IndexPage::writePage(string indexFileName, int pageNum) {
    ofstream fout(indexFileName + "_" + to_string(pageNum), ios::binary);
    
    // Write number of entries
    int size = entries.size();
    fout.write((char*)&size, sizeof(int));
    
    // Write next page pointer
    fout.write((char*)&nextPage, sizeof(int));
    
    // Write entries
    for (const auto& entry : entries) {
        fout.write((char*)&entry.first, sizeof(int));  // key
        fout.write((char*)&entry.second.first, sizeof(int));  // block
        fout.write((char*)&entry.second.second, sizeof(int));  // offset
    }
    fout.close();
}

void IndexPage::readPage(string indexFileName, int pageNum) {
    ifstream fin(indexFileName + "_" + to_string(pageNum), ios::binary);
    if (!fin) return;
    
    clear();
    
    // Read number of entries
    int size;
    fin.read((char*)&size, sizeof(int));
    
    // Read next page pointer
    fin.read((char*)&nextPage, sizeof(int));
    
    // Read entries
    for (int i = 0; i < size; i++) {
        int key, block, offset;
        fin.read((char*)&key, sizeof(int));
        fin.read((char*)&block, sizeof(int));
        fin.read((char*)&offset, sizeof(int));
        entries.push_back({key, {block, offset}});
    }
    fin.close();
}

void IndexPage::updateEntry(int key, pair<int, int> location) {
    for (auto& entry : entries) {
        if (entry.first == key) {
            entry.second = location;
            return;
        }
    }
}

pair<int, int> IndexPage::findRange(int lower_val, int higher_val)
{
    pair<int, int> result = {-1, -1};
    for (const auto& entry : entries) {
        if (entry.first >= lower_val && entry.first <= higher_val) {
            result = entry.second;
            break;
        }
    }
    return result;
}

int IndexPage::getMaxEntries() const {
    return maxEntries;
}