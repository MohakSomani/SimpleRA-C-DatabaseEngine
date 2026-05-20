#ifndef CHUNCK_H
#define CHUNCK_H

#include "logger.h"
/**
 * @brief The Chunck object is the main memory representation of a physical chunk
 *  (equivalent to a block). The Chunck class and the Chunck.h header file are at the
 *  bottom of the dependency tree when compiling files.
 */
class Chunck{
    string matrixName;
    string rowIndex;
    string chunkIndex;
    int columnCount;
    vector<int> elements;

    public:

    string chunkName = "";
    Chunck();
    Chunck(string matrixName, string rowIndex, string chunkIndex);
    Chunck(string matrixName, string rowIndex, string chunkIndex, vector<int> elements);
    vector<int> getElements();
    void writeChunk();
    ~Chunck();
};

#endif // CHUNCK_H