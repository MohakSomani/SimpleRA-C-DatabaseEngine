#include"global.h"
/**
 * @brief Parses the SORT query
 * Syntax: SORT <table-name> BY <col1>, <col2>, <col3> IN <ASC|DESC>, <ASC|DESC>, <ASC|DESC>
 * 
 * @return true if successfully parsed, false otherwise
 */
bool syntacticParseSORT() {
    logger.log("syntacticParseSORT");
    
    if (tokenizedQuery.size() < 6) {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    
    parsedQuery.queryType = SORT;
    parsedQuery.sortRelationName = tokenizedQuery[1];
    
    // Check for BY keyword
    if (tokenizedQuery[2] != "BY") {
        cout << "SYNTAX ERROR: Expected BY keyword" << endl;
        return false;
    }
    
    // Find the position of IN keyword
    int inPosition = -1;
    for (size_t i = 3; i < tokenizedQuery.size(); i++) {
        if (tokenizedQuery[i] == "IN") {
            inPosition = i;
            break;
        }
    }
    
    if (inPosition == -1 || inPosition <= 3) {
        cout << "SYNTAX ERROR: Missing IN keyword or column list" << endl;
        return false;
    }
    
    // Parse column names between BY and IN
    parsedQuery.sortColumnNames.clear();
    for (size_t i = 3; i < inPosition; i++) {
        string columnName = tokenizedQuery[i];
        // Remove comma if present
        if (columnName.back() == ',') {
            columnName.pop_back();
        }
        if (!columnName.empty()) {
            parsedQuery.sortColumnNames.push_back(columnName);
        }
    }
    
    // Parse sorting orders after IN
    parsedQuery.sortingStrategies.clear();
    for (size_t i = inPosition + 1; i < tokenizedQuery.size(); i++) {
        string order = tokenizedQuery[i];
        // Remove comma if present
        if (order.back() == ',') {
            order.pop_back();
        }
        
        if (order == "ASC") {
            parsedQuery.sortingStrategies.push_back(ASC);
        } else if (order == "DESC") {
            parsedQuery.sortingStrategies.push_back(DESC);
        } else {
            cout << "SYNTAX ERROR: Invalid sorting order. Use ASC or DESC." << endl;
            return false;
        }
    }
    
    // Validate that we have the same number of columns and sorting orders
    if (parsedQuery.sortColumnNames.size() != parsedQuery.sortingStrategies.size()) {
        cout << "SYNTAX ERROR: Number of columns (" << parsedQuery.sortColumnNames.size() 
             << ") does not match number of sorting orders (" << parsedQuery.sortingStrategies.size() << ")" << endl;
        return false;
    }
    
    return true;
}

/**
 * @brief Performs semantic checking for the SORT command
 * 
 * @return true if semantically correct, false otherwise
 */
bool semanticParseSORT() {
    logger.log("semanticParseSORT");
    
    Table* table = tableCatalogue.getTable(parsedQuery.sortRelationName);
    if (table == nullptr) {
        cout << "SEMANTIC ERROR: Table " << parsedQuery.sortRelationName << " does not exist" << endl;
        return false;
    }
    
    // Check all columns exist in table
    for (const string& column : parsedQuery.sortColumnNames) {
        if (!table->isColumn(column)) {
            cout << "SEMANTIC ERROR: Column " << column << " does not exist in table " << parsedQuery.sortRelationName << endl;
            return false;
        }
    }
    
    return true;
}

/**
 * @brief Executes the SORT command
 * 
 * @return true if execution successful
 * @return false otherwise
 */
void executeSORT() {
    logger.log("executeSORT");
    
    Table* table = tableCatalogue.getTable(parsedQuery.sortRelationName);
    std::vector<SortingOrder> orders;
    for(const auto& straegy : parsedQuery.sortingStrategies){
        switch (straegy)
        {
        case ASC:
            orders.push_back(SORT_ASC);
            break;
        case DESC:
            orders.push_back(SORT_DESC);
            break;  
        default:
            break;
        }   
    }

    bool success = table->sort(parsedQuery.sortColumnNames, orders);
    
    if (success) {
        cout << "Table " << parsedQuery.sortRelationName << " sorted successfully" << endl;
    } else {
        cout << "Error sorting table " << parsedQuery.sortRelationName << endl;
    }

}