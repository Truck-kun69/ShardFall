#include "Automation.h"
int main()
{
	int Failures = 0;
	for (FAutomationTestBase* Test : FAutomationTestBase::All())
	{
		Test->RunTest(FString());
		std::printf("%s  %s (%d checks)\n", Test->Failures ? "FAIL" : "ok  ", Test->Name, Test->Checks);
		Failures += Test->Failures;
	}
	return Failures ? 1 : 0;
}
