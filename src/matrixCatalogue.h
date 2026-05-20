#ifndef MATRIXCATALOGUE_H
#define MATRIXCATALOGUE_H

#include "matrix.h"

/**
 * @brief The MatrixCatalogue class acts as an index of matrices existing in the system.
 * Every time a matrix is added or removed, it must be updated in the catalogue.
 */
class MatrixCatalogue {
    unordered_map<string, Matrix*> matrices;

public:
    MatrixCatalogue();
    ~MatrixCatalogue();

    /**
     * @brief Inserts a Matrix into the catalogue.
     * @param matrix Pointer to the Matrix object to insert.
     */
    void insertMatrix(Matrix* matrix);

    /**
     * @brief Deletes a matrix from the catalogue.
     * This will also delete the on-disk representation (if applicable) via the Matrix destructor.
     * @param matrixName The name (identifier) of the matrix to delete.
     */
    void deleteMatrix(const string &matrixName);

    /**
     * @brief Retrieves a Matrix pointer from the catalogue.
     * @param matrixName The name of the matrix.
     * @return Pointer to the Matrix if found; nullptr otherwise.
     */
    Matrix* getMatrix(const string &matrixName);

    /**
     * @brief Checks if a matrix with the given name exists in the catalogue.
     * @param matrixName The matrix name.
     * @return true if it exists, false otherwise.
     */
    bool isMatrix(const string &matrixName);

    /**
     * @brief Prints the list of matrix names currently in the catalogue.
     */
    void print();
};

#endif // MATRIXCATALOGUE_H