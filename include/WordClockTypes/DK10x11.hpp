#pragma once

#include "ClockType.hpp"

/*
 *           Layout Front
 *                COL
 *       X 9 8 7 6 5 4 3 2 1 0
 * ROW + - - - - - - - - - - -
 *  0  | K L O K K E N S E R T
 *  1  | F E M K T Y V E S T I
 *  2  | K V A R T O S L E N D
 *  3  | M I N U T T E R K A P
 *  4  | O V E R L U N I S K E
 *  5  | H A L V D E T R T O M
 *  6  | T R E S F I R E F E M
 *  7  | S E K S Y V K O T T E
 *  8  | N I G T I E L L E V E
 *  9  | B T O L V A R M U N D
 */

class Dk10x11_t : public ClockType {
public:
    virtual LanguageAbbreviation usedLang() override {
        return LanguageAbbreviation::DK;
    };

    //------------------------------------------------------------------------------

    virtual bool hasTwenty() override { return true; }

    //------------------------------------------------------------------------------

    void drawWord(FrontWord word) override {
        switch (word) {

        case FrontWord::es_ist:
            setFrontMatrixWord(0, 4, 10);
            setFrontMatrixWord(0, 1, 2);
            break;

        case FrontWord::hour_1:
            setFrontMatrixWord(5, 4, 5);
            break;

        case FrontWord::hour_2:
            setFrontMatrixWord(5, 1, 2);
            break;

        case FrontWord::hour_3:
            setFrontMatrixWord(6, 8, 10);
            break;

        case FrontWord::hour_4:
            setFrontMatrixWord(6, 3, 6);
            break;

        case FrontWord::hour_5:
            setFrontMatrixWord(6, 0, 2);
            break;

        case FrontWord::hour_6:
            setFrontMatrixWord(7, 7, 10);
            break;

        case FrontWord::hour_7:
            setFrontMatrixWord(7, 5, 7);
            break;

        case FrontWord::hour_8:
            setFrontMatrixWord(7, 0, 3);
            break;

        case FrontWord::hour_9:
            setFrontMatrixWord(8, 9, 10);
            break;

        case FrontWord::hour_10:
            setFrontMatrixWord(8, 6, 7);
            break;

        case FrontWord::hour_11:
            setFrontMatrixWord(8, 0, 5);
            break;

        case FrontWord::hour_12:
            setFrontMatrixWord(9, 6, 9);
            break;

        case FrontWord::min_5:
            setFrontMatrixWord(1, 8, 10);
            setFrontMatrixWord(3, 3, 10);
            break;

        case FrontWord::min_10:
            setFrontMatrixWord(1, 0, 1);
            setFrontMatrixWord(3, 3, 10);
            break;

        case FrontWord::viertel:
            setFrontMatrixWord(2, 6, 10);
            break;

        case FrontWord::min_20:
            setFrontMatrixWord(1, 3, 6);
            setFrontMatrixWord(3, 3, 10);
            break;

        case FrontWord::halb:
            setFrontMatrixWord(5, 7, 10);
            break;

        case FrontWord::nach:
        case FrontWord::v_nach:
            setFrontMatrixWord(4, 7, 10);
            break;

        case FrontWord::vor:
        case FrontWord::v_vor:
            setFrontMatrixWord(4, 3, 3);
            break;

        default:
            break;
        };
    };
};

Dk10x11_t _dk10x11;
