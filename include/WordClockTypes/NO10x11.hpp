#pragma once

#include "ClockType.hpp"

/*
 *           Layout Front
 *                COL
 *       X 9 8 7 6 5 4 3 2 1 0
 * ROW + - - - - - - - - - - -
 *  0  | K L O K K E N T E R S
 *  1  | F E M A K V A R T I N
 *  2  | D O V E R S K P Å L M
 *  3  | B R H A L V G I N E K
 *  4  | E T T K V T O M T R E
 *  5  | F I R E S O L F E M A
 *  6  | S E K S J U D V I N T
 *  7  | L Å T T E N I K R O G
 *  8  | T I V E L L E V E N S
 *  9  | P A T O L V G U R O M
 */

class No10x11_t : public ClockType {
public:
    virtual LanguageAbbreviation usedLang() override {
        return LanguageAbbreviation::NO;
    };

    //------------------------------------------------------------------------------

    virtual bool hasTwenty() override { return false; }

    //------------------------------------------------------------------------------

    void drawWord(FrontWord word) override {
        switch (word) {

        case FrontWord::es_ist:
            setFrontMatrixWord(0, 4, 10);
            setFrontMatrixWord(0, 1, 2);
            break;

        case FrontWord::hour_1:
            setFrontMatrixWord(4, 8, 10);
            break;

        case FrontWord::hour_2:
            setFrontMatrixWord(4, 4, 5);
            break;

        case FrontWord::hour_3:
            setFrontMatrixWord(4, 0, 2);
            break;

        case FrontWord::hour_4:
            setFrontMatrixWord(5, 7, 10);
            break;

        case FrontWord::hour_5:
            setFrontMatrixWord(5, 1, 3);
            break;

        case FrontWord::hour_6:
            setFrontMatrixWord(6, 7, 10);
            break;

        case FrontWord::hour_7:
            setFrontMatrixWord(6, 5, 7);
            break;

        case FrontWord::hour_8:
            setFrontMatrixWord(7, 6, 9);
            break;

        case FrontWord::hour_9:
            setFrontMatrixWord(7, 4, 5);
            break;

        case FrontWord::hour_10:
            setFrontMatrixWord(8, 9, 10);
            break;

        case FrontWord::hour_11:
            setFrontMatrixWord(8, 2, 7);
            break;

        case FrontWord::hour_12:
            setFrontMatrixWord(9, 5, 8);
            break;

        case FrontWord::min_5:
            setFrontMatrixWord(1, 8, 10);
            break;

        case FrontWord::min_10:
            setFrontMatrixWord(1, 1, 2);
            break;

        case FrontWord::viertel:
            setFrontMatrixWord(1, 2, 6);
            break;

        case FrontWord::halb:
            setFrontMatrixWord(3, 5, 8);
            break;

        case FrontWord::nach:
        case FrontWord::v_nach:
            setFrontMatrixWord(2, 6, 9);
            break;

        case FrontWord::vor:
        case FrontWord::v_vor:
            setFrontMatrixWord(2, 2, 3);
            break;

        default:
            break;
        };
    };
};

No10x11_t _no10x11;
