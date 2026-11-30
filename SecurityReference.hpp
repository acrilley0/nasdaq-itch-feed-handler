#pragma once

#include "Utils.hpp"

typedef struct {
    char symbol[8];
    u16 stock_locate;
    char market_category;
    char financial_status_indicator;
    char authenticity;
    char issue_classification;
    char issue_sub_type[2];
} SecurityReferenceInfo;
