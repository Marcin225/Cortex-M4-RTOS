#include "target_tests.h"

void OS_Test_Delay_Run(void);
void OS_Test_FPU_Run(void);
void OS_Test_StackOverflow_Run(void);
void OS_Test_Stress_Run(void);
void OS_Test_TickOverflow_Run(void);

void OS_TargetTests_Run(void)
{
    // OS_Test_Delay_Run();
    // OS_Test_FPU_Run();
    // OS_Test_StackOverflow_Run();
    OS_Test_TickOverflow_Run();

    // OS_Test_Stress_Run();
}