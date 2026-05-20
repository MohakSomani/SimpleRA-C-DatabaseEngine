#ifndef SYNTACTICPARSER_H
#define SYNTACTICPARSER_H

#include "tableCatalogue.h"
#include "matrixCatalogue.h"

using namespace std;

enum QueryType
{
    CLEAR,
    CROSS,
    DISTINCT,
    EXPORT,
    INDEX,
    JOIN,
    LIST,
    LOAD,
    PRINT,
    PROJECTION,
    RENAME,
    SELECTION,
    SORT,

    // Source command
    SOURCE,

    // Matrix operations
    LOAD_MATRIX,
    PRINT_MATRIX,
    EXPORT_MATRIX,
    ROTATE,
    CROSSTRANSPOSE,
    CHECKANTISYM,

    // Order By command
    ORDER_BY,

    // Group By command
    GROUP_BY,

    // Indexing commands
    SEARCH,
    INSERT,
    UPDATE,
    DELETE,

    UNDETERMINED
};

enum BinaryOperator
{
    LESS_THAN,
    GREATER_THAN,
    LEQ,
    GEQ,
    EQUAL,
    NOT_EQUAL,
    NO_BINOP_CLAUSE
};

enum SortingStrategy
{
    ASC,
    DESC,
    NO_SORT_CLAUSE
};

enum SelectType
{
    COLUMN,
    INT_LITERAL,
    NO_SELECT_CLAUSE
};

enum AggregationType
{
    COUNT,
    SUM,
    AVG,
    MIN,
    MAX,
    NO_AGGREGATE
};

class ParsedQuery {

public:
    QueryType queryType = UNDETERMINED;

    string clearRelationName = "";

    string crossResultRelationName = "";
    string crossFirstRelationName = "";
    string crossSecondRelationName = "";

    string distinctResultRelationName = "";
    string distinctRelationName = "";

    string exportRelationName = "";

    IndexingStrategy indexingStrategy = NOTHING;
    string indexColumnName = "";
    string indexRelationName = "";

    BinaryOperator joinBinaryOperator = NO_BINOP_CLAUSE;
    string joinResultRelationName = "";
    string joinFirstRelationName = "";
    string joinSecondRelationName = "";
    string joinFirstColumnName = "";
    string joinSecondColumnName = "";

    string loadRelationName = "";

    string printRelationName = "";

    string projectionResultRelationName = "";
    vector<string> projectionColumnList;
    string projectionRelationName = "";

    string renameFromColumnName = "";
    string renameToColumnName = "";
    string renameRelationName = "";

    SelectType selectType = NO_SELECT_CLAUSE;
    BinaryOperator selectionBinaryOperator = NO_BINOP_CLAUSE;
    string selectionResultRelationName = "";
    string selectionRelationName = "";
    string selectionFirstColumnName = "";
    string selectionSecondColumnName = "";
    int selectionIntLiteral = 0;

    // SortingStrategy sortingStrategy = NO_SORT_CLAUSE;
    // string sortResultRelationName = "";
    // string sortColumnName = "";
    // string sortRelationName = "";

    // Matrix operations
    string primaryMatrixName = "";
    string secondaryMatrixName = "";

    string sourceFileName = "";

    // For Sort
    string sortResultRelationName = "";
    string sortRelationName = "";
    vector<string> sortColumnNames; // Modified to handle multiple columns
    vector<SortingStrategy> sortingStrategies; // Modified to handle multiple sorting strategies

    // For Order By
    string orderByResultRelationName = "";
    string orderByRelationName = "";
    string orderByColumnName = "";
    SortingStrategy orderBySortingStrategy = NO_SORT_CLAUSE;

    // For Group By
    string groupByResultRelationName = "";
    string groupByAttribute = "";
    string groupByRelationName = "";
    AggregationType groupByHavingAggregationName = NO_AGGREGATE;
    string groupByHavingColumnName = "";
    BinaryOperator groupByHavingBinOp = NO_BINOP_CLAUSE;
    int groupByHavingValue = 0;
    AggregationType groupByReturnAggregationName = NO_AGGREGATE;
    string groupByReturnColumnName = "";


    // For Indexing commands

    // Search CMD
    string searchRelationName = "";
    BinaryOperator searchBinaryOperator = NO_BINOP_CLAUSE;
    string searchConditionColumn = "";
    int searchConditionValue = 0;
    string searchResultTableName = "";
    // For Delete CMD
    string deleteRelationName = "";
    string deleteConditionColumn = "";
    BinaryOperator deleteBinaryOperator = NO_BINOP_CLAUSE;
    int deleteConditionValue = 0;

    ParsedQuery();
    void clear();

    // Insert CMD
    string insertTableName = "";
    vector<pair<string, int>> insertColumnValuePairs;

    // For UPDATE operation
    string updateTableName = "";
    string updateConditionColumn = "";
    string updateColumnName = "";
    BinaryOperator updateBinaryOperator = NO_BINOP_CLAUSE;
    int updateConditionValue = 0;
    int updateValue = 0;
};

bool syntacticParse();
bool syntacticParseCLEAR();
bool syntacticParseCROSS();
bool syntacticParseDISTINCT();
bool syntacticParseEXPORT();
bool syntacticParseINDEX();
bool syntacticParseJOIN();
bool syntacticParseLIST();
bool syntacticParseLOAD();
bool syntacticParsePRINT();
bool syntacticParsePROJECTION();
bool syntacticParseRENAME();
bool syntacticParseSELECTION();
bool syntacticParseSORT();
bool syntacticParseSOURCE();

// Matrix operations
bool syntacticParseLOAD_MATRIX();
bool syntacticParsePRINT_MATRIX();
bool syntacticParseEXPORT_MATRIX();
bool syntacticParseROTATE();
bool syntacticParseCROSSTRANSPOSE();
bool syntacticParseCHECKANTISYM();

// Order By operation
bool syntacticParseORDERBY();

// Group By operation
bool syntacticParseGROUPBY();

// Indexing commands
bool syntacticParseSEARCH();
bool syntacticParseINSERT();
bool syntacticParseUPDATE();
bool syntacticParseDELETE();

bool isFileExists(string tableName);
bool isQueryFile(string fileName);


#endif // SYNTACTICPARSER_H