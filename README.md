# SimpleRA

**SimpleRA** is a project implementing key matrix operations as part of Project Phase 1 by Team 32. The system supports:

- Executing multiple queries via a source file
- Loading, printing, and exporting matrices
- Rotating matrices 90° clockwise
- Cross-transposing matrices
- Checking anti-symmetry between matrices

## Getting Started

### Compilation
1. Navigate to the project directory:
   ```bash
   cd SimpleRA/src
   ```
2. Clean and build the project:
   ```bash
   make clean
   make
   ```

### Running the Server
After compilation, an executable named `server` is created in the `src` directory. Run it with:
```bash
./server
```

## Commands Overview

### SOURCE
**Syntax:**
```plaintext
SOURCE <filename>
```
Executes a script file (with `.ra` extension) located in the data directory.

**Example:**
```plaintext
SOURCE TEST
```

### LOAD MATRIX
**Syntax:**
```plaintext
LOAD MATRIX <matrix_name>
```
Loads a matrix from a CSV file found in the data folder.

**Example:**
```plaintext
LOAD MATRIX M1
```

### PRINT MATRIX
**Syntax:**
```plaintext
PRINT MATRIX <matrix_name>
```
Displays the contents of a matrix (limited to 20 rows and columns).

**Example:**
```plaintext
PRINT MATRIX M1
```

### EXPORT MATRIX
**Syntax:**
```plaintext
EXPORT MATRIX <matrix_name>
```
Exports a matrix to a CSV file in the `/data` directory.

**Example:**
```plaintext
EXPORT MATRIX M1
```

### ROTATE
**Syntax:**
```plaintext
ROTATE <matrix_name>
```
Rotates a matrix 90° clockwise.

**Example:**
```plaintext
ROTATE M1
```

### CROSSTRANSPOSE
**Syntax:**
```plaintext
CROSSTRANSPOSE <matrix_name1> <matrix_name2>
```
Performs an in-place cross-transposition of two matrices.

**Example:**
```plaintext
CROSSTRANSPOSE M1 M2
```

### CHECKANTISYM
**Syntax:**
```plaintext
CHECKANTISYM <matrix_name1> <matrix_name2>
```
Checks if two matrices satisfy the anti-symmetry condition \( A = -B^T \).

**Example:**
```plaintext
CHECKANTISYM M1 M2
```

## Internals

### Modified or Newly Created Components
- **Source Execution:** Created `Source.cpp` for executing multiple commands sequentially.
- **Matrix Handling:** `matrix.h` and `matrix.cpp` define matrix structures and operations.
- **Matrix Catalogue:** `matrixCatalogue.h` and `matrixCatalogue.cpp` manage matrices in the system.
- **Buffer Manager:** Implements a FIFO-based memory pool to handle chunks efficiently.
- **Chunk Management:** Manages matrix blocks stored as files (`.blk`).
- **Executors:** Implement parsing and execution logic for all commands.
- **Logging & Server Updates:** Enhanced logging and integrated new commands into the server.

## Assumptions
- Matrices are square and of size \( n \times n \), where \( n \leq 10^4 \).
- Only integer values are supported.
- Matrices larger than 1KB require temporary files (`/data/temp`).
- chunk files are in temp buffer, we can write to Disk as .csv if the temp buffer size is capped to max 3 blocks of 1KB.
## Known Limitations
- Non-square matrices are not supported.
- Error messages could be more descriptive.
- Assumes all CSV files are well-formed.

## Contributions

- **Prakhar Singhal**:
  - Implemented chunk structures, `LOAD`, `EXPORT`, and `PRINT` commands.
  - Optimized buffer management and debugging.

- **Mohak Somani**:
  - Implemented `ROTATE`, `CROSSTRANSPOSE`, and `CHECKANTISYM` commands.
  - Focused on error handling and optimization.

- **Nitendra Varma**:
  - Assisted in testing, validation, and brainstorming ideas.

- **Team Collaboration**:
  - Design discussions, GitHub repository management, and version control.

## Repository
For more details, visit the [SimpleRA GitHub Repo](https://github.com/DS-Spring25/course-project-team_32).
