#include <config/shared/monitor/MonitorRule.hpp>

#include <gtest/gtest.h>

using namespace Config;

TEST(MonitorRule, sdrEotfChangeIsASoftMismatch) {
    CMonitorRule rule, other;
    EXPECT_EQ(rule.compare(other), COMPARISON_FULL_MATCH);

    other.m_sdrEotf = NTransferFunction::TF_GAMMA22;
    EXPECT_EQ(rule.compare(other), COMPARISON_SOFT_MISMATCH);
}

TEST(MonitorRule, VrrOnlyOverrideAvoidsLayoutAndModeChanges) {
    CMonitorRule rule, other;
    other.m_vrr = 0;
    EXPECT_EQ(rule.compare(other), COMPARISON_VRR_ONLY);
    EXPECT_EQ(other.compare(rule), COMPARISON_VRR_ONLY);
    rule.m_vrr = 3;
    EXPECT_EQ(rule.compare(other), COMPARISON_VRR_ONLY);
    other.m_vrr = 3;
    EXPECT_EQ(rule.compare(other), COMPARISON_FULL_MATCH);

    other.m_vrr.reset();
    other.m_offset = {0, 0};
    EXPECT_EQ(rule.compare(other), COMPARISON_SOFT_MISMATCH);
    other.m_refreshRate = 144;
    EXPECT_EQ(rule.compare(other), COMPARISON_NO_MATCH);
}
