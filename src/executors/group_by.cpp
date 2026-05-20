#include "global.h"

/**
 * @brief Parses GROUP BY query syntax
 */
bool syntacticParseGROUPBY()
{
    logger.log("syntacticParseGROUPBY");

    if (tokenizedQuery.size() < 13 ||
        tokenizedQuery[1] != "<-" ||
        tokenizedQuery[2] != "GROUP" ||
        tokenizedQuery[3] != "BY" ||
        tokenizedQuery[5] != "FROM" ||
        tokenizedQuery[7] != "HAVING" ||
        tokenizedQuery[11] != "RETURN")
    {
        cout << "SYNTAX ERROR hohoho" << endl;
        return false;
    }

    parsedQuery.groupByResultRelationName = tokenizedQuery[0];
    parsedQuery.groupByAttribute = tokenizedQuery[4];
    parsedQuery.groupByRelationName = tokenizedQuery[6];

    // Parse HAVING clause
    string havingLHS = tokenizedQuery[8];
    size_t openParen = havingLHS.find('(');
    size_t closeParen = havingLHS.find(')');

    if (openParen == string::npos || closeParen == string::npos || openParen >= closeParen)
    {
        parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(NO_AGGREGATE);
        parsedQuery.groupByHavingColumnName = havingLHS;
    }
    else
    {
        string aggregateFunc = havingLHS.substr(0, openParen);
        if (aggregateFunc == "MAX")
            parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(MAX);
        else if (aggregateFunc == "MIN")
            parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(MIN);
        else if (aggregateFunc == "SUM")
            parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(SUM);
        else if (aggregateFunc == "AVG")
            parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(AVG);
        else if (aggregateFunc == "COUNT")
            parsedQuery.groupByHavingAggregationName = static_cast<AggregationType>(COUNT);
        else
        {
            cout << "SYNTAX ERROR: Invalid aggregate function" << endl;
            return false;
        }
        parsedQuery.groupByHavingColumnName = havingLHS.substr(openParen + 1, closeParen - openParen - 1);
    }

    // Parse operator
    string havingOP = tokenizedQuery[9];
    if (havingOP == "<")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(LESS_THAN);
    else if (havingOP == ">")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(GREATER_THAN);
    else if (havingOP == "<=")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(LEQ);
    else if (havingOP == ">=")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(GEQ);
    else if (havingOP == "=")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(EQUAL);
    else if (havingOP == "!=")
        parsedQuery.groupByHavingBinOp = static_cast<BinaryOperator>(NOT_EQUAL);
    else
    {
        cout << "SYNTAX ERROR: Invalid operator" << endl;
        return false;
    }

    // Parse value
    try
    {
        parsedQuery.groupByHavingValue = stoi(tokenizedQuery[10]);
    }
    catch (...)
    {
        cout << "SYNTAX ERROR: Invalid numeric value" << endl;
        return false;
    }

    // Parse RETURN clause
    string returnClause = tokenizedQuery[12];
    openParen = returnClause.find('(');
    closeParen = returnClause.find(')');

    if (openParen == string::npos || closeParen == string::npos || openParen >= closeParen)
    {
        parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(NO_AGGREGATE);
        parsedQuery.groupByReturnColumnName = returnClause;
    }
    else
    {
        string aggregateFunc = returnClause.substr(0, openParen);
        if (aggregateFunc == "MAX")
            parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(MAX);
        else if (aggregateFunc == "MIN")
            parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(MIN);
        else if (aggregateFunc == "SUM")
            parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(SUM);
        else if (aggregateFunc == "AVG")
            parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(AVG);
        else if (aggregateFunc == "COUNT")
            parsedQuery.groupByReturnAggregationName = static_cast<AggregationType>(COUNT);
        else
        {
            cout << "SYNTAX ERROR: Invalid aggregate function" << endl;
            return false;
        }
        parsedQuery.groupByReturnColumnName = returnClause.substr(openParen + 1, closeParen - openParen - 1);
    }

    parsedQuery.queryType = GROUP_BY;
    return true;
}

/**
 * @brief Validates semantic correctness of GROUP BY query
 */
bool semanticParseGROUPBY()
{
    logger.log("semanticParseGROUPBY");

    if (tableCatalogue.isTable(parsedQuery.groupByResultRelationName))
    {
        cout << "SEMANTIC ERROR: Result table already exists" << endl;
        return false;
    }

    Table *table = tableCatalogue.getTable(parsedQuery.groupByRelationName);
    if (!table)
    {
        cout << "SEMANTIC ERROR: Source table doesn't exist" << endl;
        return false;
    }

    if (!table->isColumn(parsedQuery.groupByAttribute))
    {
        cout << "SEMANTIC ERROR: Grouping column doesn't exist" << endl;
        return false;
    }

    if (!table->isColumn(parsedQuery.groupByHavingColumnName))
    {
        cout << "SEMANTIC ERROR: HAVING column doesn't exist" << endl;
        return false;
    }

    if (!table->isColumn(parsedQuery.groupByReturnColumnName))
    {
        cout << "SEMANTIC ERROR: RETURN column doesn't exist" << endl;
        return false;
    }

    return true;
}

/**
 * @brief Calculates aggregate value for a column
 */
double calculateAggregate(vector<vector<int>> &rows, int colIndex, AggregationType func)
{
    if (rows.empty())
        return 0;

    switch (func)
    {
    case MAX:
    {
        int maxVal = rows[0][colIndex];
        for (auto &row : rows)
            maxVal = max(maxVal, row[colIndex]);
        return maxVal;
    }
    case MIN:
    {
        int minVal = rows[0][colIndex];
        for (auto &row : rows)
            minVal = min(minVal, row[colIndex]);
        return minVal;
    }
    case COUNT:
        return rows.size();
    case SUM:
    {
        int sum = 0;
        for (auto &row : rows)
            sum += row[colIndex];
        return sum;
    }
    case AVG:
    {
        int sum = 0;
        for (auto &row : rows)
            sum += row[colIndex];
        return (double)sum / rows.size();
    }
    case NO_AGGREGATE:
        return rows[0][colIndex];
    default:
        return 0;
    }
}
string toString(AggregationType aggType)
{
    switch (aggType)
    {
    case MAX:
        return "MAX";
    case MIN:
        return "MIN";
    case SUM:
        return "SUM";
    case AVG:
        return "AVG";
    case COUNT:
        return "COUNT";
    case NO_AGGREGATE:
        return "";
    default:
        return "";
    }
}
/**
 * @brief Executes GROUP BY operation with memory constraints
 */
void executeGROUPBY()
{
    logger.log("executeGROUPBY");

    Table *sourceTable = tableCatalogue.getTable(parsedQuery.groupByRelationName);
    int groupColIndex = sourceTable->getColumnIndex(parsedQuery.groupByAttribute);
    int havingColIndex = sourceTable->getColumnIndex(parsedQuery.groupByHavingColumnName);
    int returnColIndex = sourceTable->getColumnIndex(parsedQuery.groupByReturnColumnName);

    // Prepare result table columns
    string returnColName = toString(parsedQuery.groupByReturnAggregationName) + parsedQuery.groupByReturnColumnName;
    vector<string> resultColumns = {parsedQuery.groupByAttribute, returnColName};

    // Initialize result table without CSV file
    Table *resultTable = new Table();
    resultTable->tableName = parsedQuery.groupByResultRelationName;
    resultTable->columns = resultColumns;
    resultTable->columnCount = resultColumns.size();
    resultTable->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * resultColumns.size()));
    resultTable->rowCount = 0;
    resultTable->blockCount = 0;
    resultTable->sourceFileName = ""; // No CSV file
    resultTable->rowsPerBlockCount.clear();

    // Flush any existing pages
    bufferManager.flushTable(resultTable->tableName);

    // Process groups without sorting
    Cursor cursor(sourceTable->tableName, 0);
    unordered_map<int, vector<vector<int>>> groups;
    vector<int> row;

    // Collect all groups
    while (!(row = cursor.getNext()).empty())
    {
        int groupValue = row[groupColIndex];
        groups[groupValue].push_back(row);
    }

    // Process each group and write results
    vector<vector<int>> resultBuffer;
    int resultPageCounter = 0;

    for (auto &[groupValue, groupRows] : groups)
    {
        double aggValue = calculateAggregate(groupRows, havingColIndex,
                                             parsedQuery.groupByHavingAggregationName);

        bool conditionMet = false;
        switch (parsedQuery.groupByHavingBinOp)
        {
        case EQUAL:
            conditionMet = (aggValue == parsedQuery.groupByHavingValue);
            break;
        case LESS_THAN:
            conditionMet = (aggValue < parsedQuery.groupByHavingValue);
            break;
        case LEQ:
            conditionMet = (aggValue <= parsedQuery.groupByHavingValue);
            break;
        case GREATER_THAN:
            conditionMet = (aggValue > parsedQuery.groupByHavingValue);
            break;
        case GEQ:
            conditionMet = (aggValue >= parsedQuery.groupByHavingValue);
            break;
        case NOT_EQUAL:
            conditionMet = (aggValue != parsedQuery.groupByHavingValue);
            break;
        }

        if (conditionMet)
        {
            double resultValue = calculateAggregate(groupRows, returnColIndex,
                                                    parsedQuery.groupByReturnAggregationName);
            resultBuffer.push_back({groupValue, (int)resultValue});
            resultTable->rowCount++;

            if (resultBuffer.size() >= resultTable->maxRowsPerBlock)
            {
                bufferManager.writePage(resultTable->tableName, resultPageCounter,
                                        resultBuffer, resultBuffer.size());
                resultTable->rowsPerBlockCount.push_back(resultBuffer.size());
                resultPageCounter++;
                resultBuffer.clear();
            }
        }
    }

    // Write remaining results
    if (!resultBuffer.empty())
    {
        bufferManager.writePage(resultTable->tableName, resultPageCounter,
                                resultBuffer, resultBuffer.size());
        resultTable->rowsPerBlockCount.push_back(resultBuffer.size());
        resultPageCounter++;
    }

    // Finalize table metadata
    resultTable->blockCount = resultPageCounter;

    // Ensure all pages are properly written
    bufferManager.flushTable(resultTable->tableName);

    // cout << "Before sorting - Row count: " << resultTable->rowCount << endl;

    // First register the table in the catalogue
    tableCatalogue.insertTable(resultTable);

    // Sort the result table
    // cout << "Sorting based on attribute: " << parsedQuery.groupByAttribute << endl;
    vector<string> sortAttributes = {parsedQuery.groupByAttribute};
    vector<SortingOrder> sortOrders{SORT_ASC};

    // Make sure the table is properly initialized before sorting
    if (!resultTable->sort(sortAttributes, sortOrders))
    {
        cout << "Error: Sorting failed!" << endl;
    }
    else
    {
        // cout << "Sorting completed successfully" << endl;
    }

    // Ensure sorted data is written to disk
    bufferManager.flushTable(resultTable->tableName);

    cout << "GROUP BY completed. Result table: " << parsedQuery.groupByResultRelationName << endl;
}