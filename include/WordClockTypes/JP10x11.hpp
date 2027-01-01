#pragma once

#include "ClockType.hpp"

/*
 *           Layout Front
 *                COL
 *       X 9 8 7 6 5 4 3 2 1 0
 * ROW + - - - - - - - - - - -
 *  0  | 現 在 の 時 刻 は 春 夏 秋 冬 空
 *  1  | 一 時 東 二 時 西 三 時 南 北 星
 *  2  | 山 四 時 川 五 時 森 六 時 海 石
 *  3  | 七 時 花 八 時 鳥 九 時 風 雪 光
 *  4  | 松 十 時 竹 十 一 時 梅 十 二 時
 *  5  | 半 草 桜 林 虹 ま で 雲 木 波 土
 *  6  | あ と 金 二 十 五 分 火 水 東 西
 *  7  | 空 二 十 分 星 十 五 分 海 山 川
 *  8  | 十 分 花 鳥 五 分 風 雪 松 竹 梅
 *  9  | 春 夏 秋 冬 森 林 虹 雲 光 で す
 */

class Jp10x11_t : public ClockType {
public:
    virtual LanguageAbbreviation usedLang() override {
        return LanguageAbbreviation::JP;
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
            setFrontMatrixWord(0, 5, 10);
            setFrontMatrixWord(9, 0, 1);
            break;

        case FrontWord::hour_1:
            setFrontMatrixWord(1, 9, 10);
            break;

        case FrontWord::hour_2:
            setFrontMatrixWord(1, 6, 7);
            break;

        case FrontWord::hour_3:
            setFrontMatrixWord(1, 3, 4);
            break;

        case FrontWord::hour_4:
            setFrontMatrixWord(2, 8, 9);
            break;

        case FrontWord::hour_5:
            setFrontMatrixWord(2, 5, 6);
            break;

        case FrontWord::hour_6:
            setFrontMatrixWord(2, 2, 3);
            break;

        case FrontWord::hour_7:
            setFrontMatrixWord(3, 9, 10);
            break;

        case FrontWord::hour_8:
            setFrontMatrixWord(3, 6, 7);
            break;

        case FrontWord::hour_9:
            setFrontMatrixWord(3, 3, 4);
            break;

        case FrontWord::hour_10:
            setFrontMatrixWord(4, 8, 9);
            break;

        case FrontWord::hour_11:
            setFrontMatrixWord(4, 4, 6);
            break;

        case FrontWord::hour_12:
            setFrontMatrixWord(4, 0, 2);
            break;

        case FrontWord::min_5:
            setFrontMatrixWord(8, 5, 6);
            break;

        case FrontWord::min_10:
            setFrontMatrixWord(8, 9, 10);
            break;

        case FrontWord::viertel:
            setFrontMatrixWord(7, 3, 5);
            break;

        case FrontWord::min_20:
            setFrontMatrixWord(7, 7, 9);
            break;

        case FrontWord::min_25:
            setFrontMatrixWord(6, 4, 7);
            break;

        case FrontWord::halb:
            setFrontMatrixWord(5, 10, 10);
            break;

        case FrontWord::vor:
        case FrontWord::v_vor:
            setFrontMatrixWord(5, 4, 5);
            setFrontMatrixWord(6, 9, 10);
            break;

        default:
            break;
        };
    };
};

Jp10x11_t _jp10x11;
