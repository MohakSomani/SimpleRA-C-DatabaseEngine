#ifndef BUFFER_MANAGER_H
#define BUFFER_MANAGER_H

#include "page.h"
#include "chunck.h"

/**
 * @brief The BufferManager is responsible for reading pages to the main memory.
 * Recall that large files are broken and stored as blocks in the hard disk. The
 * minimum amount of memory that can be read from the disk is a block whose size
 * is indicated by BLOCK_SIZE. within this system we simulate blocks by
 * splitting and storing the file as multiple files each of one BLOCK_SIZE,
 * although this isn't traditionally how it's done. You can alternatively just
 * random access to the point where a block begins within the same
 * file. In this system we assume that the the sizes of blocks and pages are the
 * same. 
 * 
 * <p>
 * The buffer can hold multiple pages quantified by BLOCK_COUNT. The
 * buffer manager follows the FIFO replacement policy i.e. the first block to be
 * read in is replaced by the new incoming block. This replacement policy should
 * be transparent to the executors i.e. the executor should not know if a block
 * was previously present in the buffer or was read in from the disk. 
 * </p>
 *
 */
class BufferManager {

    deque<Page> pages; 
    deque<Chunck> chuncks;

    bool inPool(string pageName);
    Page getFromPool(string pageName);
    Page insertIntoPool(string tableName, int pageIndex);
    Page insertIntoPool(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount);
    Page insertIntoPool(string indexFileName, int pageIndex, vector<pair<int, pair<int, int>>>& entries, int nextPage);

    // Chunck Pool
    bool inPoolChunck(string chunckName);
    Chunck getFromPoolChunck(string chunckName);
    Chunck insertIntoPoolChunck(string matrixName, string rowIndex, string chunkIndex);

public:

    BufferManager();
    Page getPage(string tableName, int pageIndex);
    Page getIndexPage(string indexFileName, int pageIndex);
    void writePage(string pageName, vector<vector<int>> rows);
    void writePage(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount);
    void writeIndexPage(string indexFileName, int pageIndex, vector<pair<int, pair<int, int>>>& entries, int nextPage);
    void deleteFile(string tableName, int pageIndex);
    void deleteIndexFile(string indexFileName, int pageIndex);
    void deleteFile(string fileName);
    void flushPool();
    void flushTable(string tableName);
    void flushIndexPages(string indexFileName);

    // Chunck Pool Operations
    Chunck getChunck(string matrixName, string rowIndex, string chunkIndex);
    void writeChunck(string matrixName, string rowIndex, string chunkIndex, vector<int> elements);
    void deleteFileChunck(string matrixName, string rowIndex, string chunkIndex);
    void deleteFileChunck(string fileName);
    void writeChunck(string matrixName, string rowIndex, string chunkIndex, vector<int> elements, int rowCount);    
};

#endif // BUFFER_MANAGER_H