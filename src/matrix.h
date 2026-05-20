#ifndef MATRIX_H
#define MATRIX_H

#include "cursor.h"

using namespace std;

class Matrix {
public:
    // Matrix metadata.
    // The internal (on-disk) representation is stored in ../data/temp/
    string matrixName;       // Logical name/identifier.
    string headerFile;       // Header file in temp folder, e.g., "../data/temp/MyMatrix.mat"
    unsigned int numRows;    // Number of rows.
    unsigned int numCols;    // Number of columns.

    // Constructors & Destructor
    Matrix();
    Matrix(const string &name, unsigned int numRows, unsigned int numCols);
    ~Matrix();

    // ============================================================
    // CSV Loading and Exporting
    // ============================================================
    /**
     * @brief Load matrix data from CSV in ../data/<matrixName>.csv.
     * 
     * Reads the CSV one row at a time (each row is a line with comma‐separated integers)
     * and writes the internal representation (header and pages) into ../data/temp/.
     *
     * @return true on success, false otherwise.
     */
    bool loadFromCSV();

    /**
     * @brief Export the current internal (on‑disk) representation to a CSV file in ../data/.
     *
     * @return true on success, false otherwise.
     */
    bool exportToCSV();

    // ============================================================
    // Persistence Methods for Internal Representation (Disk-Based)
    // ============================================================
    /**
     * @brief Write the header file containing metadata.
     *
     * Format: 
     *     MATRIX <matrixName> <numRows> <numCols> <CHUNK_SIZE>
     *
     * Stored in ../data/temp/<matrixName>.mat.
     *
     * @return true on success.
     */
    bool writeHeader();

    /**
     * @brief Read the header file to load matrix metadata.
     *
     * @return true on success.
     */
    bool readHeader();

    /**
     * @brief Write a complete row (by splitting into one or more chunks).
     *
     * @param row The row index (0-based).
     * @param rowData Vector of integers representing the row (size must equal numCols).
     * @return true on success, false otherwise.
     */
    bool writeRow(unsigned int row, const vector<int>& rowData);

    /**
     * @brief Read a complete row from disk by reading its chunks and concatenating them.
     *
     * @param row The row index.
     * @param rowData (output) Vector to receive the row’s data.
     * @return true on success, false otherwise.
     */
    bool readRow(unsigned int row, vector<int>& rowData);

    /**
     * @brief Read a complete column from disk by reading each row and extracting the column.
     * 
     * @param col The column index.
     * @param colData (output) Vector to receive the column’s data.
     * @return true on success, false otherwise.
     */
    bool readColumn(unsigned int col, vector<int>& colData);

    // ============================================================
    // Chunk-Level Methods (Page Operations)
    // ============================================================
    /**
     * @brief Get one chunk (i.e. one disk page) of a row.
     *
     * @param row The row index.
     * @param chunkIndex The index of the chunk within the row (0-based).
     * @param chunkData (output) Vector of integers read from the chunk.
     * @return true on success, false otherwise.
     */
    bool getChunk(unsigned int row, unsigned int chunkIndex, vector<int>& chunkData);

    /**
     * @brief Write one chunk for a given row.
     *
     * @param row The row index.
     * @param chunkIndex The index of the chunk (0-based).
     * @param chunkData The vector of integers to write.
     * @return true on success, false otherwise.
     */
    bool setChunk(unsigned int row, unsigned int chunkIndex, const vector<int>& chunkData);

    /**
     * @brief Compute the number of chunks required per row.
     *
     * @return The number of chunks per row.
     */
    unsigned int getChunksPerRow() const;

    /**
     * @brief Helper method to compute the file name for a given row chunk.
     *
     * Files are stored in "../data/temp/" with naming convention:
     *     <matrixName>_<row>_<chunkIndex>.blk
     *
     * @param row The row index.
     * @param chunkIndex The chunk number.
     * @return The corresponding file name.
     */
    string getChunkFileName(unsigned int row, unsigned int chunkIndex) const;

    // ============================================================
    // Element-Level Access (without loading entire matrix)
    // ============================================================
    /**
     * @brief Get the element at position (row, col).
     *
     * @param row The row index.
     * @param col The column index.
     * @return The integer value at that position.
     * @throws runtime_error on error.
     */
    int getElement(unsigned int row, unsigned int col);

    /**
     * @brief Set the element at position (row, col) to the given value.
     *
     * @param row The row index.
     * @param col The column index.
     * @param value The new value.
     * @return true on success, false otherwise.
     */
    bool setElement(unsigned int row, unsigned int col, int value);
    
    // ============================================================
    // Matrix Operations (Using Disk-Based Pages)
    // ============================================================
    /**
     * @brief Transpose this matrix into the provided destination matrix.
     *
     * The destination matrix must have dimensions (numCols x numRows).
     * The method processes one page (or one row chunk) at a time.
     *
     * @param dest The destination matrix to receive the transpose.
     * @return true on success, false otherwise.
     */
    bool transposeTo(Matrix &dest);
    
    /**
     * @brief Transpose this matrix.
     *
     * Transposition is done in-place.
     *
     * @return true on success, false otherwise.
     */
    bool transpose();

    /**
     * @brief Rotate this matrix 90° clockwise.
     *
     * This is implemented by first obtaining the transpose and then reversing each row.
     *
     * @return true on success, false otherwise.
     */
    bool rotate90();

    /**
     * @brief Resizes the matrix to rowNum x colNum, adds padded zeroes
     * and drops elements as neccesary, tries avoiding droppping elements 
     * by squeezing the elements if possible 
     * 
     * @param rowNum The new number of rows for the matrix
     * @param colNum The new number of columns for the matrix
     */
    bool resize(unsigned int rowNum, unsigned int colNum);

    /**
     * @brief Swap two matrices in place
     * 
     * @param A First matrix
     * @param B Second matrix
     * @return true on success, false otherwise
     */
    static bool swap(Matrix &A, Matrix &B);
    
    /**
     * @brief Cross-transpose two matrices.
     *
     * Given matrices A and B, this static function computes their transposes and then swaps them.
     * That is, after the operation A becomes Bᵀ and B becomes Aᵀ.
     *
     * @param A First matrix (will become Bᵀ).
     * @param B Second matrix (will become Aᵀ).
     * @return true on success, false otherwise.
     */
    static bool crossTranspose(Matrix &A, Matrix &B);
    
    /**
     * @brief Check if two matrices are antisymmetric to each other.
     *
     * That is, for all valid indices, A[i][j] == -B[j][i]. (For square matrices this implies
     * each diagonal element is 0.)
     *
     * @param A First matrix.
     * @param B Second matrix.
     * @return true if antisymmetric, false otherwise.
     */
    static bool areAntisymmetric( Matrix &A, Matrix &B);
    
    
    // ============================================================
    // Debugging and Testing
    // ============================================================
    /**
     * @brief Print the matrix to the console.
     */
    void print();
};

#endif // MATRIX_H