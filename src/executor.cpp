#include"global.h"

void executeCommand(){

    switch(parsedQuery.queryType){
        case CLEAR: executeCLEAR(); break;
        case CROSS: executeCROSS(); break;
        case DISTINCT: executeDISTINCT(); break;
        case EXPORT: executeEXPORT(); break;
        case INDEX: executeINDEX(); break;
        case JOIN: executeJOIN(); break;
        case LIST: executeLIST(); break;
        case LOAD: executeLOAD(); break;
        case PRINT: executePRINT(); break;
        case PROJECTION: executePROJECTION(); break;
        case RENAME: executeRENAME(); break;
        case SELECTION: executeSELECTION(); break;
        case SORT: executeSORT(); break;

        // Source command
        case SOURCE: executeSOURCE(); break;

        // Matrix operations
        case LOAD_MATRIX: executeLOAD_MATRIX(); break;
        case PRINT_MATRIX: executePRINT_MATRIX(); break;
        case EXPORT_MATRIX: executeEXPORT_MATRIX(); break;
        case ROTATE: executeROTATE(); break;
        case CROSSTRANSPOSE: executeCROSSTRANSPOSE(); break;
        case CHECKANTISYM: executeCHECKANTISYM(); break;

        // Order By
        case ORDER_BY: executeORDERBY(); break;

        // Group By
        case GROUP_BY: executeGROUPBY(); break;

        // For Indexing Commands
        case SEARCH: executeSEARCH(); break;
        case INSERT: executeINSERT(); break;
        case DELETE: executeDELETE(); break;
        case UPDATE: executeUPDATE(); break;

        default: cout<<"PARSING ERROR"<<endl;
    }

    return;
}


void printRowCount(int rowCount){
    cout<<"\n\nRow Count: "<<rowCount<<endl;
    return;
}