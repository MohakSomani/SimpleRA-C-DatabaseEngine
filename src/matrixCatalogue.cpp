#include "global.h"

MatrixCatalogue::MatrixCatalogue() {
    logger.log("MatrixCatalogue::MatrixCatalogue");
}

MatrixCatalogue::~MatrixCatalogue() {
    logger.log("MatrixCatalogue::~MatrixCatalogue");
    // Clean up all matrices.
    for (auto &pair : matrices) {
        // Optionally, if your Matrix class has an unload() method,
        // you can call it here before deleting.
        // Example: pair.second->unload();
        delete pair.second;
    }
    matrices.clear();
}

void MatrixCatalogue::insertMatrix(Matrix* matrix) {
    logger.log("MatrixCatalogue::insertMatrix");
    matrices[matrix->matrixName] = matrix;
}

void MatrixCatalogue::deleteMatrix(const string &matrixName) {
    logger.log("MatrixCatalogue::deleteMatrix");
    if (matrices.count(matrixName)) {
        // Optionally, call an unload method here if defined.
        // matrices[matrixName]->unload();
        delete matrices[matrixName];
        matrices.erase(matrixName);
    }
}

Matrix* MatrixCatalogue::getMatrix(const string &matrixName) {
    logger.log("MatrixCatalogue::getMatrix");
    if (matrices.count(matrixName))
        return matrices[matrixName];
    return nullptr;
}

bool MatrixCatalogue::isMatrix(const string &matrixName) {
    logger.log("MatrixCatalogue::isMatrix");
    return matrices.find(matrixName) != matrices.end();
}

void MatrixCatalogue::print() {
    logger.log("MatrixCatalogue::print");
    cout << "\nMATRICES" << endl;
    for (const auto &entry : matrices) {
        cout << entry.first << endl;
    }
}
