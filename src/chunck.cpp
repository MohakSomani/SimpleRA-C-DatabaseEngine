#include "global.h"

/**
 * @brief Construct a new Chunck object. Never used as part of the code
 */

Chunck::Chunck()
{
    this->matrixName = "";
    this->rowIndex = "";
    this->chunkIndex = "";
    this->columnCount = 0;
    this->elements.clear();
}

/**
 * @brief Destroy the Chunck:: Chunck object
 * 
 * Destructor for the Chunck class. When a Chunck object is destroyed, the temporary 
 * file storing the Chunck is deleted.
 */
Chunck::~Chunck()
{
    logger.log("Chunck::~Chunck");
    remove(this->chunkName.c_str());
    return;
}

/**
 * @brief Construct a new Chunck:: Chunck object given the matrix name, row index and chunk index
 *  When a matrix is loaded into memory, it is broken up into chunks. Each chunk is stored in a different file named
 *  <matrixName>_<row>_<chunkIndex>.blk
 * @param matrixName
 * @param rowIndex
 * @param chunkIndex
 */
Chunck::Chunck(string matrixName, string rowIndex, string chunkIndex)
{
    logger.log("Chunck::Chunck");
    this->matrixName = matrixName;
    this->rowIndex = rowIndex;
    this->chunkIndex = chunkIndex;

    this->chunkName = "../data/temp/" + this->matrixName + "_" + this->rowIndex + "_" + this->chunkIndex + ".blk";
    ifstream fin(this->chunkName, ios::in);

    if(!fin.is_open())
    {
        cerr << "Error opening chunk file for reading: " << this->chunkName << endl;
    }

    this->elements.clear();
    int number;
    while(fin >> number)
        this->elements.push_back(number);
    fin.close();

    this->columnCount = this->elements.size();
    return;
}


/**
 * @brief Construct a new Chunck:: Chunck object given the matrix name, row index, chunk index and elements
 *  When a matrix is loaded into memory, it is broken up into chunks. Each chunk is stored in a different file named
 *  <matrixName>_<row>_<chunkIndex>.blk
 * @param matrixName
 * @param rowIndex
 * @param chunkIndex
 * @param elements
 */
Chunck::Chunck(string matrixName, string rowIndex, string chunkIndex, vector<int> elements)
{
    logger.log("Chunck::Chunck");
    this->matrixName = matrixName;
    this->rowIndex = rowIndex;
    this->chunkIndex = chunkIndex;
    this->elements = elements;

    this->chunkName = "../data/temp/" + this->matrixName + "_" + this->rowIndex + "_" + this->chunkIndex + ".blk";
    ofstream fout(this->chunkName, ios::out);

    if(!fout.is_open())
    {
        cerr << "Error opening chunk file for writing: " << this->chunkName << endl;
    }

    for(size_t i = 0; i < this->elements.size(); i++)
        fout << this->elements[i] << " ";
    fout << "\n";
    fout.close();

    this->columnCount = this->elements.size();
    return;
}

/**
 * @brief Get the elements object
 * 
 * @return vector<int> 
 */
vector<int> Chunck::getElements()
{
    logger.log("Chunck::getElements");
    return this->elements;
}

/**
 * @brief Write the chunk to the disk
 * 
 */
void Chunck::writeChunk()
{
    logger.log("Chunck::writeChunk");
    ofstream fout(this->chunkName, ios::trunc);

    for(size_t i = 0; i < this->elements.size(); i++)
        fout << this->elements[i] << " ";
    fout << "\n";
    fout.close();
    return;
}