#pragma once
#include "Core.h"
#include <set>
#define WITH_DEV_AUTOMATION_TESTS 1
namespace EAutomationTestFlags { enum Type { EditorContext = 1, EngineFilter = 2 }; inline int operator|(Type A, Type B) { return int(A) | int(B); } }
struct FAutomationTestBase
{
	const char* Name; int Failures = 0; int Checks = 0; std::set<std::wstring> Seen;
	static std::vector<FAutomationTestBase*>& All() { static std::vector<FAutomationTestBase*> L; return L; }
	explicit FAutomationTestBase(const char* N) : Name(N) { All().push_back(this); }
	virtual ~FAutomationTestBase() = default;
	virtual bool RunTest(const FString&) = 0;
	bool Report(const TCHAR* What, bool bOk) { ++Checks; if (!bOk) { ++Failures; if (Seen.insert(What).second) { std::printf("    FAILED: %ls\n", What); } } return bOk; }
	bool TestTrue(const TCHAR* W, bool B) { return Report(W, B); }
	bool TestFalse(const TCHAR* W, bool B) { return Report(W, !B); }
	bool TestEqual(const TCHAR* W, int32 A, int32 B) { if (A != B) { std::printf("    got %d, expected %d\n", A, B); } return Report(W, A == B); }
	bool TestEqual(const TCHAR* W, float A, float B) { return Report(W, std::abs(A - B) < 1e-4f); }
	template <typename T> bool TestNotNull(const TCHAR* W, const T* P) { return Report(W, P != nullptr); }
};
#define IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, Pretty, Flags) \
	struct Class : FAutomationTestBase { Class() : FAutomationTestBase(Pretty) { (void)(Flags); } bool RunTest(const FString&) override; }; static Class Class##Instance;
