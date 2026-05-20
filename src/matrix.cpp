#include "matrix.h"
#include "global.h"

// In our system a "chunk" (or block) is the maximum number of integers that
// can be stored in one disk page. (If a row is too long, it is divided into several chunks.)
const unsigned int CHUNK_SIZE = (BLOCK_SIZE * 1024 / sizeof(int));

// ============================
// Constructors & Destructor
// ============================

Matrix::Matrix() : matrixName(""), headerFile(""), numRows(0), numCols(0) {
    logger.log("Matrix::Matrix - default constructor");
}

Matrix::Matrix(const string &name, unsigned int numRows, unsigned int numCols)
    : matrixName(name), numRows(numRows), numCols(numCols) {
    logger.log("Matrix::Matrix - parameterized constructor");
    // The header file is stored in the temp directory.
    headerFile = "../data/temp/" + matrixName + ".mat";
}

Matrix::~Matrix() {
    logger.log("Matrix::~Matrix");
    // On-disk files persist beyond the lifetime of this object.
}

// ============================
// CSV Loading and Exporting
// ============================

bool Matrix::loadFromCSV() {
    logger.log("Matrix::loadFromCSV");
    // Construct the CSV file name in ../data/
    string csvFile = "../data/" + matrixName + ".csv";
    ifstream fin(csvFile);
    if (!fin.is_open()) {
        cerr << "Error opening CSV file: " << csvFile << endl;
        return false;
    }
    
    vector<string> lines;
    string line;
    while(getline(fin, line)) {
        if (!line.empty())
            lines.push_back(line);
    }
    fin.close();
    
    if (lines.empty()) {
        cerr << "CSV file is empty: " << csvFile << endl;
        return false;
    }
    
    // Determine number of rows and columns.
    numRows = lines.size();
    {
        // Parse first line to determine number of columns.
        istringstream iss(lines[0]);
        string token;
        vector<int> temp;
        while(getline(iss, token, ',')) {
            // trim spaces (if any)
            token.erase(remove_if(token.begin(), token.end(), ::isspace), token.end());
            if (!token.empty())
                temp.push_back(stoi(token));
        }
        numCols = temp.size();
    }
    
    // Write the header to the internal representation.
    if (!writeHeader()) {
        cerr << "Error writing header for matrix: " << matrixName << endl;
        return false;
    }
    
    // Process each CSV line and store as a row.
    for (unsigned int r = 0; r < numRows; r++) {
        istringstream iss(lines[r]);
        string token;
        vector<int> rowData;
        while(getline(iss, token, ',')) {
            token.erase(remove_if(token.begin(), token.end(), ::isspace), token.end());
            if (!token.empty())
                rowData.push_back(stoi(token));
        }
        if (rowData.size() != numCols) {
            cerr << "Row " << r << " has " << rowData.size() << " columns; expected " << numCols << endl;
            return false;
        }
        if (!writeRow(r, rowData)) {
            cerr << "Error writing row " << r << " to internal representation." << endl;
            return false;
        }
    }
    return true;
}

bool Matrix::exportToCSV() {
    logger.log("Matrix::exportToCSV");
    // Export the internal representation back to a CSV file in ../data/
    string outFile = "../data/" + matrixName + ".csv";
    ofstream fout(outFile);
    if (!fout.is_open()) {
        cerr << "Error opening file for exporting CSV: " << outFile << endl;
        return false;
    }
    // Write each row.
    for (unsigned int r = 0; r < numRows; r++) {
        vector<int> rowData;
        if (!readRow(r, rowData)) {
            cerr << "Error reading row " << r << " during export." << endl;
            return false;
        }
        // Write comma-separated row.
        for (unsigned int c = 0; c < rowData.size(); c++) {
            fout << rowData[c];
            if (c < rowData.size()-1)
                fout << ", ";
        }
        fout << "\n";
    }
    fout.close();
    return true;
}

// ============================
// Persistence Methods (Internal Representation)
// ============================

bool Matrix::writeHeader() {
    logger.log("Matrix::writeHeader");
    ofstream fout(headerFile);
    if (!fout.is_open()) {
        cerr << "Error opening header file for writing: " << headerFile << endl;
        return false;
    }
    // Format: MATRIX <matrixName> <numRows> <numCols> <CHUNK_SIZE>
    fout << "MATRIX " << matrixName << " " << numRows << " " << numCols << " " << CHUNK_SIZE << "\n";
    fout.close();
    return true;
}

bool Matrix::readHeader() {
    logger.log("Matrix::readHeader");
    ifstream fin(headerFile);
    if (!fin.is_open()) {
        cerr << "Error opening header file for reading: " << headerFile << endl;
        return false;
    }
    string header;
    fin >> header >> matrixName >> numRows >> numCols;
    int fileChunkSize;
    fin >> fileChunkSize;
    if (header != "MATRIX") {
        cerr << "Invalid header in file: " << headerFile << endl;
        return false;
    }
    if (fileChunkSize != CHUNK_SIZE) {
        cerr << "Warning: Chunk size in header (" << fileChunkSize
             << ") does not match expected (" << CHUNK_SIZE << ")." << endl;
    }
    fin.close();
    return true;
}

bool Matrix::writeRow(unsigned int row, const vector<int>& rowData) {
    logger.log("Matrix::writeRow");
    if (rowData.size() != numCols) {
        cerr << "Row data size (" << rowData.size() << ") does not match matrix columns (" << numCols << ")." << endl;
        return false;
    }
    unsigned int chunks = getChunksPerRow();
    for (unsigned int c = 0; c < chunks; c++) {
        unsigned int start = c * CHUNK_SIZE;
        unsigned int end = min(start + CHUNK_SIZE, numCols);
        vector<int> chunkData(rowData.begin() + start, rowData.begin() + end);
        if (!setChunk(row, c, chunkData)) {
            cerr << "Error writing chunk " << c << " of row " << row << endl;
            return false;
        }
    }
    return true;
}

bool Matrix::readRow(unsigned int row, vector<int>& rowData) {
    logger.log("Matrix::readRow");
    rowData.clear();
    unsigned int chunks = getChunksPerRow();
    for (unsigned int c = 0; c < chunks; c++) {
        vector<int> chunkData;
        if (!getChunk(row, c, chunkData)) {
            cerr << "Error reading chunk " << c << " of row " << row << endl;
            return false;
        }
        rowData.insert(rowData.end(), chunkData.begin(), chunkData.end());
    }
    // Trim in case the last chunk was padded.
    if (rowData.size() > numCols)
        rowData.resize(numCols);
    return true;
}

bool Matrix::readColumn(unsigned int col, vector<int>& colData) {
    logger.log("Matrix::readColumn");
    colData.clear();
    for (unsigned int r = 0; r < numRows; r++) {
        vector<int> rowData;
        if (!readRow(r, rowData)) {
            cerr << "Error reading row " << r << " for column " << col << endl;
            return false;
        }
        colData.push_back(rowData[col]);
    }
    return true;
}

// ============================
// Chunk-Level Methods
// ============================

bool Matrix::getChunk(unsigned int row, unsigned int chunkIndex, vector<int>& chunkData) {
    logger.log("Matrix::getChunk");
    string chunkFile = getChunkFileName(row, chunkIndex);
    ifstream fin(chunkFile);
    if (!fin.is_open()) {
        cerr << "Error opening chunk file for reading: " << chunkFile << endl;
        return false;
    }
    chunkData.clear();
    int val;
    while (fin >> val)
        chunkData.push_back(val);
    fin.close();
    return true;
}

bool Matrix::setChunk(unsigned int row, unsigned int chunkIndex, const vector<int>& chunkData) {
    logger.log("Matrix::setChunk");
    string chunkFile = getChunkFileName(row, chunkIndex);
    ofstream fout(chunkFile);
    if (!fout.is_open()) {
        cerr << "Error opening chunk file for writing: " << chunkFile << endl;
        return false;
    }
    // Write space-separated integers.
    for (size_t i = 0; i < chunkData.size(); i++)
        fout << chunkData[i] << " ";
    fout << "\n";
    fout.close();
    return true;
}

unsigned int Matrix::getChunksPerRow() const {
    return (numCols + CHUNK_SIZE - 1) / CHUNK_SIZE;
}

string Matrix::getChunkFileName(unsigned int row, unsigned int chunkIndex) const {
    // Files are stored in ../data/temp/
    return "../data/temp/" + matrixName + "_" + to_string(row) + "_" + to_string(chunkIndex) + ".blk";
}

// ============================
// Element-Level Access
// ============================

int Matrix::getElement(unsigned int row, unsigned int col) {
    unsigned int chunkIndex = col / CHUNK_SIZE;
    unsigned int offset = col % CHUNK_SIZE;
    vector<int> chunkData;
    if (!getChunk(row, chunkIndex, chunkData))
        throw runtime_error("Error reading chunk for element access.");
    if (offset >= chunkData.size())
        throw runtime_error("Offset exceeds chunk data size.");
    return chunkData[offset];
}

bool Matrix::setElement(unsigned int row, unsigned int col, int value) {
    unsigned int chunkIndex = col / CHUNK_SIZE;
    unsigned int offset = col % CHUNK_SIZE;
    vector<int> chunkData;
    if (!getChunk(row, chunkIndex, chunkData)) {
        cerr << "Error reading chunk for element update." << endl;
        return false;
    }
    if (offset >= chunkData.size()) {
        cerr << "Offset exceeds chunk data size." << endl;
        return false;
    }
    chunkData[offset] = value;
    if (!setChunk(row, chunkIndex, chunkData)) {
        cerr << "Error writing updated chunk." << endl;
        return false;
    }
    return true;
}

// ============================
// Matrix Operations
// ============================

bool Matrix::transposeTo(Matrix &dest) {
    logger.log("Matrix::transposeTo");
    // 'this' is (numRows x numCols); dest must be (numCols x numRows)
    if (dest.numRows != numCols || dest.numCols != numRows) {
        cerr << "Destination dimensions do not match transpose requirements." << endl;
        return false;
    }
    // Process one row at a time.
    for (unsigned int i = 0; i < numRows; i++) {
        unsigned int chunks = getChunksPerRow();
        for (unsigned int c = 0; c < chunks; c++) {
            vector<int> chunkData;
            if (!getChunk(i, c, chunkData)) {
                cerr << "Error reading chunk " << c << " from row " << i << endl;
                return false;
            }
            // For each element in this chunk:
            for (unsigned int j = 0; j < chunkData.size(); j++) {
                unsigned int col = c * CHUNK_SIZE + j;
                if (col >= numCols)
                    break;
                // In the transposed matrix, element (i, col) becomes (col, i)
                if (!dest.setElement(col, i, chunkData[j])) {
                    cerr << "Error setting element in transposed matrix at (" << col << ", " << i << ")" << endl;
                    return false;
                }
            }
        }
    }
    return true;
}

bool Matrix::transpose() {
    logger.log("Matrix::transpose");
    vector<int> tempChunk1, tempChunk2;
    unsigned int chunks = getChunksPerRow();

    // Process the matrix block by block
    for (unsigned int i = 0; i < numRows; i++) {
        for (unsigned int j = i + 1; j < numCols; j++) {
            // Read the elements at (i, j) and (j, i)
            if (!getChunk(i, j / CHUNK_SIZE, tempChunk1)) {
                cerr << "Error reading chunk from row " << i << endl;
                return false;
            }
            if (!getChunk(j, i / CHUNK_SIZE, tempChunk2)) {
                cerr << "Error reading chunk from row " << j << endl;
                return false;
            }

            // Calculate offsets
            unsigned int offset_i = j % CHUNK_SIZE; // Offset in row i's chunk
            unsigned int offset_j = i % CHUNK_SIZE; // Offset in row j's chunk

            // Swap the elements
            int temp = tempChunk1[offset_i];
            tempChunk1[offset_i] = tempChunk2[offset_j];
            tempChunk2[offset_j] = temp;

            // Write back both chunks
            if (!setChunk(i, j / CHUNK_SIZE, tempChunk1)) {
                cerr << "Error writing chunk to row " << i << endl;
                return false;
            }
            if (!setChunk(j, i / CHUNK_SIZE, tempChunk2)) {
                cerr << "Error writing chunk to row " << j << endl;
                return false;
            }
        }
    }

    // Update dimensions and header
    std::swap(numRows, numCols);
    return writeHeader();
}

bool Matrix::resize(unsigned int rowNum, unsigned int colNum) {
    logger.log("Matrix::resize");
    
    // Save original dimensions
    unsigned int oldRows = numRows;
    unsigned int oldCols = numCols;

    if(rowNum == oldRows && colNum == oldCols) {
        // No change needed
        return true;
    }

    vector<int> buffer;

    // Update dimensions
    numRows = rowNum;
    numCols = colNum;
    if (!writeHeader()) {
        cerr << "Error writing header during resize" << endl;
        return false;
    }

    // Calculate new chunks needed per row
    unsigned int newChunksPerRow = (colNum + CHUNK_SIZE - 1) / CHUNK_SIZE;
    unsigned int oldChunksPerRow = (oldCols + CHUNK_SIZE - 1) / CHUNK_SIZE;

    // Process row by row to minimize chunk access
    for (unsigned int i = 0; i < min(oldRows, rowNum); i++) {
        // Read entire old row at once
        vector<int> oldRowData;
        if (!readRow(i, oldRowData)) {
            cerr << "Error reading row " << i << " during resize" << endl;
            return false;
        }

        // Prepare new row data
        vector<int> newRowData;
        // Copy existing elements or pad with zeros
        for (unsigned int j = 0; j < colNum; j++) {
            if (j < oldCols && j < oldRowData.size()) {
                newRowData.push_back(oldRowData[j]);
            } else {
                newRowData.push_back(0); // Pad with zeros
            }
        }

        // Write new row data
        if (!writeRow(i, newRowData)) {
            cerr << "Error writing row " << i << " during resize" << endl;
            return false;
        }

        // Clean up any extra chunks from old row
        for (unsigned int c = newChunksPerRow; c < oldChunksPerRow; c++) {
            string chunkFile = getChunkFileName(i, c);
            remove(chunkFile.c_str());
        }
    }

    // If expanding rows, fill new rows with zeros
    for (unsigned int i = oldRows; i < rowNum; i++) {
        vector<int> newRowData(colNum, 0);
        if (!writeRow(i, newRowData)) {
            cerr << "Error writing new row " << i << " during resize" << endl;
            return false;
        }
    }

    // Clean up any extra row chunks if shrinking
    for (unsigned int i = rowNum; i < oldRows; i++) {
        for (unsigned int c = 0; c < oldChunksPerRow; c++) {
            string chunkFile = getChunkFileName(i, c);
            remove(chunkFile.c_str());
        }
    }

    return true;
}

bool Matrix::swap(Matrix &A, Matrix &B) {
    logger.log("Matrix::swap");

    // Save the original dimensions
    unsigned int origARows = A.numRows;
    unsigned int origACols = A.numCols;
    unsigned int origBRows = B.numRows;
    unsigned int origBCols = B.numCols;

    // Step 1: First expand matrices if (before any data swapping)
    if (!A.resize(max(origARows, origBRows), max(origACols, origBCols))) {
        cerr << "Error expanding matrix A to accommodate B's dimensions" << endl;
        return false;
    }
    if (!B.resize(max(origARows, origBRows), max(origACols, origBCols))) {
        cerr << "Error expanding matrix B to accommodate A's dimensions" << endl;
        return false;
    }
    

    // Calculate chunks needed for each matrix
    unsigned int chunksPerRowA = (origACols + CHUNK_SIZE - 1) / CHUNK_SIZE;
    unsigned int chunksPerRowB = (origBCols + CHUNK_SIZE - 1) / CHUNK_SIZE;
    unsigned int minRows = min(origARows, origBRows);
    unsigned int minChunksPerRow = min(chunksPerRowA, chunksPerRowB);

    vector<int> chunkA, chunkB;

    // Step 2: Swap overlapping regions
    for (unsigned int i = 0; i < minRows; i++) {
        for (unsigned int c = 0; c < minChunksPerRow; c++) {
            if (!A.getChunk(i, c, chunkA) || !B.getChunk(i, c, chunkB)) {
                cerr << "Error reading chunks for swap at row " << i << ", chunk " << c << endl;
                return false;
            }
            
            // For last chunk, ensure proper sizes
            if (c == minChunksPerRow - 1) {
                unsigned int lastChunkSizeA = (c == chunksPerRowA - 1) ? 
                    (origACols - c * CHUNK_SIZE) : CHUNK_SIZE;
                unsigned int lastChunkSizeB = (c == chunksPerRowB - 1) ? 
                    (origBCols - c * CHUNK_SIZE) : CHUNK_SIZE;
                chunkA.resize(lastChunkSizeA);
                chunkB.resize(lastChunkSizeB);
            }

            if (!A.setChunk(i, c, chunkB) || !B.setChunk(i, c, chunkA)) {
                cerr << "Error writing chunks for swap at row " << i << ", chunk " << c << endl;
                return false;
            }
        }
    }

    // Step 3: Handle extra columns in wider matrix
    if (chunksPerRowA > chunksPerRowB) {
        // A is wider - Move A's extra columns to B
        for (unsigned int i = 0; i < minRows; i++) {
            for (unsigned int c = minChunksPerRow; c < chunksPerRowA; c++) {
                if (!A.getChunk(i, c, chunkA)) {
                    cerr << "Error reading extra chunks from A" << endl;
                    return false;
                }
                // Handle last chunk size
                if (c == chunksPerRowA - 1) {
                    chunkA.resize(origACols - c * CHUNK_SIZE);
                }
                if (!B.setChunk(i, c, chunkA)) {
                    return false;
                }
            }
        }
    } else if (chunksPerRowB > chunksPerRowA) {
        // B is wider - Move B's extra columns to A
        for (unsigned int i = 0; i < minRows; i++) {
            for (unsigned int c = minChunksPerRow; c < chunksPerRowB; c++) {
                if (!B.getChunk(i, c, chunkB)) {
                    cerr << "Error reading extra chunks from B" << endl;
                    return false;
                }
                // Handle last chunk size
                if (c == chunksPerRowB - 1) {
                    chunkB.resize(origBCols - c * CHUNK_SIZE);
                }
                if (!A.setChunk(i, c, chunkB)) {
                    return false;
                }
            }
        }
    }

    // Step 4: Handle extra rows in taller matrix
    if (origARows > origBRows) {
        // A is taller - Move A's extra rows to B
        for (unsigned int i = minRows; i < origARows; i++) {
            for (unsigned int c = 0; c < chunksPerRowA; c++) {
                if (!A.getChunk(i, c, chunkA)) {
                    cerr << "Error reading extra rows from A" << endl;
                    return false;
                }
                // Handle last chunk size
                if (c == chunksPerRowA - 1) {
                    chunkA.resize(origACols - c * CHUNK_SIZE);
                }
                if (!B.setChunk(i, c, chunkA)) {
                    return false;
                }
            }
        }
    } else if (origBRows > origARows) {
        // B is taller - Move B's extra rows to A
        for (unsigned int i = minRows; i < origBRows; i++) {
            for (unsigned int c = 0; c < chunksPerRowB; c++) {
                if (!B.getChunk(i, c, chunkB)) {
                    cerr << "Error reading extra chunks from B" << endl;
                    return false;
                }
                // Handle last chunk size
                if (c == chunksPerRowB - 1) {
                    chunkB.resize(origBCols - c * CHUNK_SIZE);
                }
                if (!A.setChunk(i, c, chunkB)) {
                    return false;
                }
            }
        }
    }

    // Step 5: Finally, resize matrices down to their final dimensions
    // Only resize down, never up at this stage
    if (!A.resize(origBRows, origBCols)) {
        cerr << "Error resizing matrix A to final dimensions" << endl;
        return false;
    }
    if (!B.resize(origARows, origACols)) {
        cerr << "Error resizing matrix B to final dimensions" << endl;
        return false;
    }

    return true;
}

bool Matrix::rotate90() {
    logger.log("Matrix::rotate90");
    // A 90° clockwise rotation can be obtained by transposing then reversing each row.
    // print();
    // transpose the matrix
    if (!transpose()) {
        cerr << "Error transposing matrix for 90° rotation." << endl;
        return false;
    }
    // print();
    // Reverse each row after the transpose.
for (unsigned int i = 0; i < numRows; i++) {
    unsigned int totalChunks = getChunksPerRow();
    // Swap pairs of chunks.
    for (unsigned int c = 0; c < totalChunks / 2; c++) {
        unsigned int leftIndex = c;
        unsigned int rightIndex = totalChunks - 1 - c;
        vector<int> leftChunk, rightChunk;
        if (!getChunk(i, leftIndex, leftChunk)) {
            cerr << "Error reading left chunk " << leftIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
        if (!getChunk(i, rightIndex, rightChunk)) {
            cerr << "Error reading right chunk " << rightIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
        // Reverse the chunks in memory.
        reverse(leftChunk.begin(), leftChunk.end());
        reverse(rightChunk.begin(), rightChunk.end());
        // Swap the reversed chunks.
        if (!setChunk(i, leftIndex, rightChunk)) {
            cerr << "Error writing right chunk " << leftIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
        if (!setChunk(i, rightIndex, leftChunk)) {
            cerr << "Error writing left chunk " << rightIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
    }
    // For an odd number of chunks, reverse the middle one.
    if (totalChunks % 2 != 0) {
        vector<int> middleChunk;
        unsigned int midIndex = totalChunks / 2;
        if (!getChunk(i, midIndex, middleChunk)) {
            cerr << "Error reading middle chunk " << midIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
        reverse(middleChunk.begin(), middleChunk.end());
        if (!setChunk(i, midIndex, middleChunk)) {
            cerr << "Error writing middle chunk " << midIndex << " for row " << i << " during 90° rotation." << endl;
            return false;
        }
    }
}

    // print();
    return true;
}

bool Matrix::crossTranspose(Matrix &A, Matrix &B) {
    logger.log("Matrix::crossTranspose");

    if (!A.transpose()) {
        cerr << "Error transposing matrix A" << endl;
        return false;
    }
    if (!B.transpose()) {
        cerr << "Error transposing matrix B" << endl;
        return false;
    }

    if(!Matrix::swap(A, B)){
        cerr << "Error swapping the matrices" << endl;
        return false;
    }

    return true;
}

bool Matrix::areAntisymmetric(Matrix &A, Matrix &B) {
    logger.log("Matrix::areAntisymmetric");
    // For A and B to be antisymmetric, we require A[i][j] == -B[j][i]
    // Therefore, A must be (m x n) and B must be (n x m).
    if (A.numRows != B.numCols || A.numCols != B.numRows) {
        cerr << "Matrix dimensions do not allow antisymmetry check." << endl;
        return false;
    }
    
    // Check the antisymmetry condition  
    // Get a row from A and a column from B
    // Check if A[i][j] == -B[j][i]

    for(unsigned int i = 0; i < A.numRows; i++) {
        vector<int> rowA;
        if (!A.readRow(i, rowA)) {
            cerr << "Error reading row " << i << " from matrix A." << endl;
            return false;
        }
        for(unsigned int j = 0; j < A.numCols; j++) {
            // Check the antisymmetry condition
            if (rowA[j] != -B.getElement(j,i)) {
                return false;
            }
        }
    }

    return true;
}

// ============================
// Debugging Methods
// ============================

void Matrix::print() {
    logger.log("Matrix::print");
    cout << "Matrix: " << matrixName << " (" << numRows << " x " << numCols << ")" << endl;
    // print a max of 20 elements for each row and column
    unsigned int maxPrintRows = numRows < 20 ? numRows : 20;
    unsigned int maxPrintCols = numCols < 20 ? numCols : 20;
    for (unsigned int i = 0; i < maxPrintRows; i++) {
        vector<int> rowData;
        if (!readRow(i, rowData)) {
            cerr << "Error reading row " << i << " for printing." << endl;
            return;
        }
        for (unsigned int j = 0; j < maxPrintCols; j++) {
            cout << rowData[j] << " ";
        }
        cout << endl;
    }
}