#pragma once

#include "ClockType.hpp"

/*
 *           Layout Front
 *                COL
 *       X 9 8 7 6 5 4 3 2 1 0
 * ROW + - - - - - - - - - - -
 *  0  | J E J S O U J E D N A
 *  1  | D V Ě Č T Y Ř I P Ě T
 *  2  | D E V Ě T Ř I S E D M
 *  3  | Š E S T D V A N Á C T
 *  4  | O S M J E D E N Á C T
 *  5  | D E S E T K D E S E T
 *  6  | D V A C E T Ř I C E T
 *  7  | Č T Y Ř I C E T L O K
 *  8  | P A T N Á C T N U L A
 *  9  | P A D E S Á T K P Ě T
 */

class Cz10x11_t : public ClockType {
public:
    virtual LanguageAbbreviation usedLang() override {
        return LanguageAbbreviation::CZ;
    };

    //------------------------------------------------------------------------------

    virtual bool isRomanLanguage() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasTwenty() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasTwentyfive() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasThirtyfive() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasForty() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasDreiviertel() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasFifty() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasFiftyFive() override { return true; }

    //------------------------------------------------------------------------------

    void drawWord(FrontWord word) override {
        switch (word) {

        case FrontWord::es_ist:
        case FrontWord::es_ist__singular__:
            setFrontMatrixWord(0, 9, 10);
            break;

        case FrontWord::es_ist___plural___:
            setFrontMatrixWord(0, 5, 8);
            break;

        case FrontWord::hour_1:
            setFrontMatrixWord(0, 0, 4);
            break;

        case FrontWord::hour_2:
            setFrontMatrixWord(1, 8, 10);
            break;

        case FrontWord::hour_3:
            setFrontMatrixWord(2, 4, 6);
            break;

        case FrontWord::hour_4:
            setFrontMatrixWord(1, 3, 7);
            break;

        case FrontWord::hour_5:
            setFrontMatrixWord(1, 0, 2);
            break;

        case FrontWord::hour_6:
            setFrontMatrixWord(3, 7, 10);
            break;

        case FrontWord::hour_7:
            setFrontMatrixWord(2, 0, 3);
            break;

        case FrontWord::hour_8:
            setFrontMatrixWord(4, 8, 10);
            break;

        case FrontWord::hour_9:
            setFrontMatrixWord(2, 6, 10);
            break;

        case FrontWord::hour_10:
            setFrontMatrixWord(5, 6, 10);
            break;

        case FrontWord::hour_11:
            setFrontMatrixWord(4, 0, 7);
            break;

        case FrontWord::hour_12:
            setFrontMatrixWord(3, 0, 6);
            break;

        case FrontWord::min_5:
            setFrontMatrixWord(8, 0, 3);
            setFrontMatrixWord(9, 0, 2);
            break;

        case FrontWord::min_10:
            setFrontMatrixWord(5, 0, 4);
            break;

        case FrontWord::viertel:
            setFrontMatrixWord(8, 4, 10);
            break;

        case FrontWord::min_20:
            setFrontMatrixWord(6, 5, 10);
            break;

        case FrontWord::min_25:
            setFrontMatrixWord(6, 5, 10);
            setFrontMatrixWord(9, 0, 2);
            break;

        case FrontWord::halb:
            setFrontMatrixWord(6, 0, 5);
            break;

        case FrontWord::min_35:
            setFrontMatrixWord(6, 0, 5);
            setFrontMatrixWord(9, 0, 2);
            break;

        case FrontWord::min_40:
            setFrontMatrixWord(7, 3, 10);
            break;

        case FrontWord::dreiviertel:
            setFrontMatrixWord(7, 3, 10);
            setFrontMatrixWord(9, 0, 2);
            break;

        case FrontWord::min_50:
            setFrontMatrixWord(9, 4, 10);
            break;

        case FrontWord::min_55:
            setFrontMatrixWord(9, 4, 10);
            setFrontMatrixWord(9, 0, 2);
            break;

        default:
            break;
        };
    };
};

Cz10x11_t _cz10x11;
