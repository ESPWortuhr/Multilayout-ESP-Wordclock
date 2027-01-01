#pragma once

#include "ClockType.hpp"

/*
 *           Layout Front
 *                COL
 *       X 9 8 7 6 5 4 3 2 1 0
 * ROW + - - - - - - - - - - -
 *  0  | Η Σ Ω Ρ Α Τ Ε Ι Ν Α Ι
 *  1  | Μ Ι Α Δ Υ Ο Τ Ρ Ε Ι Σ
 *  2  | Τ Ε Σ Σ Ε Ρ Ι Σ Ε Ξ Ι
 *  3  | Π Ε Ν Τ Ε Λ Ε Ν Ν Ι Α
 *  4  | Ε Φ Τ Α Λ Ο Χ Τ Ω Β Ι
 *  5  | Ε Ν Τ Ε Κ Α Υ Δ Ε Κ Α
 *  6  | Δ Ω Δ Ε Κ Α Λ Π Α Ρ Α
 *  7  | Κ Α Ι Τ Ε Ι Κ Ο Σ Ι Ν
 *  8  | Π Ε Ν Τ Ε Σ Δ Ε Κ Α Ο
 *  9  | Τ Ε Τ Α Ρ Τ Ο Μ Ι Σ Η
 */

class Gr10x11_t : public ClockType {
public:
    virtual LanguageAbbreviation usedLang() override {
        return LanguageAbbreviation::GR;
    };

    //------------------------------------------------------------------------------

    virtual bool isRomanLanguage() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasTwenty() override { return true; }

    //------------------------------------------------------------------------------

    virtual bool hasTwentyfive() override { return true; }

    //------------------------------------------------------------------------------

    void drawWord(FrontWord word) override {
        switch (word) {

        case FrontWord::es_ist:
            setFrontMatrixWord(0, 10, 10);
            setFrontMatrixWord(0, 6, 8);
            setFrontMatrixWord(0, 0, 4);
            break;

        case FrontWord::hour_1:
            setFrontMatrixWord(1, 8, 10);
            break;

        case FrontWord::hour_2:
            setFrontMatrixWord(1, 5, 7);
            break;

        case FrontWord::hour_3:
            setFrontMatrixWord(1, 0, 4);
            break;

        case FrontWord::hour_4:
            setFrontMatrixWord(2, 3, 10);
            break;

        case FrontWord::hour_5:
            setFrontMatrixWord(3, 6, 10);
            break;

        case FrontWord::hour_6:
            setFrontMatrixWord(2, 0, 2);
            break;

        case FrontWord::hour_7:
            setFrontMatrixWord(4, 7, 10);
            break;

        case FrontWord::hour_8:
            setFrontMatrixWord(4, 2, 5);
            break;

        case FrontWord::hour_9:
            setFrontMatrixWord(3, 0, 4);
            break;

        case FrontWord::hour_10:
            setFrontMatrixWord(5, 0, 3);
            break;

        case FrontWord::hour_11:
            setFrontMatrixWord(5, 5, 10);
            break;

        case FrontWord::hour_12:
            setFrontMatrixWord(6, 5, 10);
            break;

        case FrontWord::min_5:
            setFrontMatrixWord(8, 6, 10);
            break;

        case FrontWord::min_10:
            setFrontMatrixWord(8, 1, 4);
            break;

        case FrontWord::viertel:
            setFrontMatrixWord(9, 4, 10);
            break;

        case FrontWord::min_20:
            setFrontMatrixWord(7, 1, 6);
            break;

        case FrontWord::min_25:
            setFrontMatrixWord(7, 1, 6);
            setFrontMatrixWord(8, 6, 10);
            break;

        case FrontWord::halb:
            setFrontMatrixWord(9, 0, 3);
            break;

        case FrontWord::nach:
        case FrontWord::v_nach:
            setFrontMatrixWord(7, 8, 10);
            break;

        case FrontWord::vor:
        case FrontWord::v_vor:
            setFrontMatrixWord(6, 0, 3);
            break;

        default:
            break;
        };
    };
};

Gr10x11_t _gr10x11;
