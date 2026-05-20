#include"global.h"

bool semanticParse(){
    logger.log("semanticParse");
    switch(parsedQuery.queryType){
        case CLEAR: return semanticParseCLEAR();
        case CROSS: return semanticParseCROSS();
        case DISTINCT: return semanticParseDISTINCT();
        case EXPORT: return semanticParseEXPORT();
        case INDEX: return semanticParseINDEX();
        case JOIN: return semanticParseJOIN();
        case LIST: return semanticParseLIST();
        case LOAD: return semanticParseLOAD();
        case PRINT: return semanticParsePRINT();
        case PROJECTION: return semanticParsePROJECTION();
        case RENAME: return semanticParseRENAME();
        case SELECTION: return semanticParseSELECTION();
        case SORT: return semanticParseSORT();

        case SOURCE: return semanticParseSOURCE();

        case LOAD_MATRIX: return semanticParseLOAD_MATRIX();
        case PRINT_MATRIX: return semanticParsePRINT_MATRIX();
        case EXPORT_MATRIX: return semanticParseEXPORT_MATRIX();
        case ROTATE: return semanticParseROTATE();
        case CROSSTRANSPOSE: return semanticParseCROSSTRANSPOSE();
        case CHECKANTISYM: return semanticParseCHECKANTISYM();

        case ORDER_BY: return semanticParseORDERBY();
        case GROUP_BY: return semanticParseGROUPBY();

        case SEARCH: return semanticParseSEARCH();
        case DELETE: return semanticParseDELETE();
        case UPDATE: return semanticParseUPDATE();
        case INSERT: return semanticParseINSERT();
        
        default: cout<<"SEMANTIC ERROR"<<endl;
    }

    return false;
}

