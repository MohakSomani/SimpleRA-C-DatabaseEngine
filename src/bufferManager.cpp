#include "global.h"

BufferManager::BufferManager()
{
    logger.log("BufferManager::BufferManager");
}

/**
 * @brief Function called to read a page from the buffer manager. If the page is
 * not present in the pool, the page is read and then inserted into the pool.
 *
 * @param tableName 
 * @param pageIndex 
 * @return Page 
 */
Page BufferManager::getPage(string tableName, int pageIndex)
{
    logger.log("BufferManager::getPage");
    string pageName = "../data/temp/"+tableName + "_Page" + to_string(pageIndex);
    if (this->inPool(pageName))
        return this->getFromPool(pageName);
    else
        return this->insertIntoPool(tableName, pageIndex);
}

/**
 * @brief Checks to see if a page exists in the pool
 *
 * @param pageName 
 * @return true 
 * @return false 
 */
bool BufferManager::inPool(string pageName)
{
    logger.log("BufferManager::inPool");
    for (auto page : this->pages)
    {
        if (pageName == page.pageName)
            return true;
    }
    return false;
}

/**
 * @brief If the page is present in the pool, then this function returns the
 * page. Note that this function will fail if the page is not present in the
 * pool.
 *
 * @param pageName 
 * @return Page 
 */
Page BufferManager::getFromPool(string pageName)
{
    logger.log("BufferManager::getFromPool");
    for (auto page : this->pages)
        if (pageName == page.pageName)
            return page;
    
    // Add default return at the end to fix the warning
    return Page(); // Return an empty/default page if no match found
}

/**
 * @brief Inserts page indicated by tableName and pageIndex into pool. If the
 * pool is full, the pool ejects the oldest inserted page from the pool and adds
 * the current page at the end. It naturally follows a queue data structure. 
 *
 * @param tableName 
 * @param pageIndex 
 * @return Page 
 */
Page BufferManager::insertIntoPool(string tableName, int pageIndex)
{
    logger.log("BufferManager::insertIntoPool");
    Page page(tableName, pageIndex);
    if (this->pages.size() >= BLOCK_COUNT)
        pages.pop_front();
    pages.push_back(page);
    return page;
}

/**
 * @brief The buffer manager is also responsible for writing pages. This is
 * called when new tables are created using assignment statements.
 *
 * @param tableName 
 * @param pageIndex 
 * @param rows 
 * @param rowCount 
 */
void BufferManager::writePage(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount)
{
    logger.log("BufferManager::writePage");
    Page page(tableName, pageIndex, rows, rowCount);
    page.writePage();
}

/**
 * @brief Deletes file names fileName
 *
 * @param fileName 
 */
void BufferManager::deleteFile(string fileName)
{
    
    if (remove(fileName.c_str()))
        logger.log("BufferManager::deleteFile: Err");
        else logger.log("BufferManager::deleteFile: Success");
}

/**
 * @brief Overloaded function that calls deleteFile(fileName) by constructing
 * the fileName from the tableName and pageIndex.
 *
 * @param tableName 
 * @param pageIndex 
 */
void BufferManager::deleteFile(string tableName, int pageIndex)
{
    logger.log("BufferManager::deleteFile");
    string fileName = "../data/temp/"+tableName + "_Page" + to_string(pageIndex);
    this->deleteFile(fileName);
}

/**
 * @brief Function called to flush a table from the buffer manager. This is
 * called when the table is modified and the old cached pages need to be
 * removed.
 * 
 * @param tableName
 */
void BufferManager::flushTable(string tableName)
{
    logger.log("BufferManager::flushTable");
    for (auto it = this->pages.begin(); it != this->pages.end();)
    {
        if (it->pageName.find(tableName) != string::npos)
            it = this->pages.erase(it);
        else
            ++it;
    }
}

/**
 * @brief Function called to read a chunck from the buffer manager. If the chunck is
 * not present in the pool, the chunck is read and then inserted into the pool.
 *
 * @param matrixName 
 * @param rowIndex 
 * @param chunkIndex 
 * @return Chunck 
 */
Chunck BufferManager::getChunck(string matrixName, string rowIndex, string chunkIndex)
{
    logger.log("BufferManager::getChunck");
    string chunckName = "../data/temp/"+matrixName + "_" + rowIndex + "_" + chunkIndex + ".blk";
    if (this->inPoolChunck(chunckName))
        return this->getFromPoolChunck(chunckName);
    else
        return this->insertIntoPoolChunck(matrixName, rowIndex, chunkIndex);
}

/**
 * @brief Checks to see if a chunck exists in the pool
 *
 * @param chunckName 
 * @return true 
 * @return false 
 */
bool BufferManager::inPoolChunck(string chunckName)
{
    logger.log("BufferManager::inPoolChunck");
    for (auto chunck : this->chuncks)
    {
        if (chunckName == chunck.chunkName)
            return true;
    }
    return false;
}

/**
 * @brief If the chunck is present in the pool, then this function returns the
 * chunck. Note that this function will fail if the chunck is not present in the
 * pool.
 *
 * @param chunckName 
 * @return Chunck 
 */
Chunck BufferManager::getFromPoolChunck(string chunckName)
{
    logger.log("BufferManager::getFromPoolChunck");
    for (auto chunck : this->chuncks)
        if (chunckName == chunck.chunkName)
            return chunck;
    
    // Add default return at the end to fix the warning
    return Chunck(); // Return an empty/default chunk if no match found
}

/**
 * @brief Inserts chunck indicated by matrixName, rowIndex and chunkIndex into pool. If the
 * pool is full, the pool ejects the oldest inserted chunck from the pool and adds
 * the current chunck at the end. It naturally follows a queue data structure. 
 *
 * @param matrixName 
 * @param rowIndex 
 * @param chunkIndex 
 * @return Chunck 
 */
Chunck BufferManager::insertIntoPoolChunck(string matrixName, string rowIndex, string chunkIndex)
{
    logger.log("BufferManager::insertIntoPoolChunck");
    Chunck chunck(matrixName, rowIndex, chunkIndex);
    if (this->chuncks.size() >= BLOCK_COUNT)
        chuncks.pop_front();
    chuncks.push_back(chunck);
    return chunck;
}

/**
 * @brief The buffer manager is also responsible for writing chuncks. This is
 * called when new matrix are created using operations. (Not implemented Yet)
 *
 * @param matrixName 
 * @param rowIndex 
 * @param chunkIndex 
 * @param elements 
 * @param rowCount 
 */
void BufferManager::writeChunck(string matrixName, string rowIndex, string chunkIndex, vector<int> elements, int rowCount)
{
    logger.log("BufferManager::writeChunck");
    Chunck chunck(matrixName, rowIndex, chunkIndex, elements);
    chunck.writeChunk();
}

/**
 * @brief Deletes file names fileName
 *
 * @param fileName 
 */
void BufferManager::deleteFileChunck(string fileName)
{
    
    if (remove(fileName.c_str()))
        logger.log("BufferManager::deleteFileChunck: Err");
        else logger.log("BufferManager::deleteFileChunck: Success");
}

/**
 * @brief Overloaded function that calls deleteFile(fileName) by constructing
 * the fileName from the matrixName, rowIndex and chunkIndex.
 *
 * @param matrixName 
 * @param rowIndex 
 * @param chunkIndex 
 */
void BufferManager::deleteFileChunck(string matrixName, string rowIndex, string chunkIndex)
{
    logger.log("BufferManager::deleteFileChunck");
    string fileName = "../data/temp/"+matrixName + "_" + rowIndex + "_" + chunkIndex + ".blk";
    this->deleteFileChunck(fileName);
}

/**
 * @brief Function called to read an index page from the buffer manager. If the index page is
 * not present in the pool, the index page is read and then inserted into the pool.
 *
 * @param indexFileName 
 * @param pageIndex 
 * @return Page 
 */
Page BufferManager::getIndexPage(string indexFileName, int pageIndex) {
    logger.log("BufferManager::getIndexPage");
    string pageName = indexFileName + "_" + to_string(pageIndex);
    if (this->inPool(pageName))
        return this->getFromPool(pageName);
    return this->insertIntoPool(indexFileName, pageIndex);
}

/**
 * @brief The buffer manager is also responsible for writing index pages. This is
 * called when new index pages are created.
 *
 * @param indexFileName 
 * @param pageIndex 
 * @param entries 
 * @param nextPage 
 */
void BufferManager::writeIndexPage(string indexFileName, int pageIndex, vector<pair<int, pair<int, int>>>& entries, int nextPage) {
    logger.log("BufferManager::writeIndexPage");
    string pageName = indexFileName + "_" + to_string(pageIndex);
    ofstream fout(pageName, ios::binary);
    
    // Write entries size
    int size = entries.size();
    fout.write((char*)&size, sizeof(int));
    
    // Write next page pointer
    fout.write((char*)&nextPage, sizeof(int));
    
    // Write entries
    for (const auto& entry : entries) {
        fout.write((char*)&entry.first, sizeof(int));
        fout.write((char*)&entry.second.first, sizeof(int));
        fout.write((char*)&entry.second.second, sizeof(int));
    }
    fout.close();
}

/**
 * @brief Deletes index file names fileName
 *
 * @param indexFileName 
 * @param pageIndex 
 */
void BufferManager::deleteIndexFile(string indexFileName, int pageIndex) {
    logger.log("BufferManager::deleteIndexFile");
    string pageName = indexFileName + "_" + to_string(pageIndex);
    if (this->inPool(pageName)) {
        for (auto it = this->pages.begin(); it != this->pages.end(); it++) {
            if (it->pageName == pageName) {
                this->pages.erase(it);
                break;
            }
        }
    }
    remove(pageName.c_str());
}

/**
 * @brief Function called to flush index pages from the buffer manager. This is
 * called when the index pages are modified and the old cached pages need to be
 * removed.
 * 
 * @param indexFileName
 */
void BufferManager::flushIndexPages(string indexFileName) {
    logger.log("BufferManager::flushIndexPages");
    for (auto it = this->pages.begin(); it != this->pages.end();) {
        if (it->pageName.find(indexFileName) != string::npos) {
            it = this->pages.erase(it);
        } else {
            it++;
        }
    }
}