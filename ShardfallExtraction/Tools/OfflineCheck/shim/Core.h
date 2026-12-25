// A tiny stand-in for the parts of Unreal's Core module this project uses.
// It exists so the rules can be tested, and the rest compiled, on a machine without Unreal.
// It is never part of the game.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

using uint8 = uint8_t; using uint16 = uint16_t; using uint32 = uint32_t; using uint64 = uint64_t;
using int8 = int8_t; using int16 = int16_t; using int32 = int32_t; using int64 = int64_t;
using TCHAR = wchar_t;
#define TEXT(x) L##x
#define MAX_int32 INT32_MAX
#define UE_SMALL_NUMBER 1.e-8f
#define UE_KINDA_SMALL_NUMBER 1.e-4f
#define UE_PI 3.1415926535f
#define FORCEINLINE inline
#define check(x) do { if (!(x)) std::abort(); } while (0)
#define ensure(x) (x)
#define PI UE_PI

#define UENUM(...)
#define USTRUCT(...)
#define UCLASS(...)
#define UINTERFACE(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define UPARAM(...)
#define DECLARE_LOG_CATEGORY_EXTERN(Name, ...) struct FLog##Name {}; extern FLog##Name Name
#define DEFINE_LOG_CATEGORY(Name) FLog##Name Name
#define UE_LOG(Category, Verbosity, Format, ...) do { (void)Category; (void)FString::Printf(Format, ##__VA_ARGS__); } while (0)

template <typename T> std::remove_reference_t<T>&& MoveTemp(T&& V) { return static_cast<std::remove_reference_t<T>&&>(V); }

class FString
{
public:
	FString() = default;
	FString(const TCHAR* In) : S(In ? In : L"") {}
	FString(std::wstring In) : S(std::move(In)) {}
	const TCHAR* operator*() const { return S.c_str(); }
	int32 Len() const { return static_cast<int32>(S.size()); }
	bool IsEmpty() const { return S.empty(); }
	void Reset() { S.clear(); }
	FString& operator+=(const FString& O) { S += O.S; return *this; }
	friend FString operator+(const FString& A, const FString& B) { return FString(A.S + B.S); }
	friend FString operator+(const FString& A, const TCHAR* B) { return FString(A.S + B); }
	friend FString operator+(const TCHAR* A, const FString& B) { return FString(A + B.S); }
	bool operator==(const FString& O) const { return S == O.S; }
	FString ToUpper() const { return *this; }
	FString TrimStartAndEnd() const { return *this; }
	FString Left(int32 N) const { return FString(S.substr(0, N)); }
	static FString FromInt(int32 V) { return FString(std::to_wstring(V)); }
	// A template, so wrong argument types (an FString instead of *FString, say) are caught below.
	template <typename... A> static FString Printf(const TCHAR* Format, A... Args)
	{
		static_assert(((std::is_arithmetic_v<A> || std::is_pointer_v<A> || std::is_enum_v<A>) && ...), "Printf needs plain values; use *String for FString");
		wchar_t Buffer[1024];
		std::swprintf(Buffer, 1024, Format, Args...);
		return FString(Buffer);
	}
	static FString Join(const class TArrayOfStrings&, const TCHAR*);
	std::wstring S;
};

enum EName { NAME_None };
class FName
{
public:
	FName() = default;
	FName(EName) {}
	FName(const TCHAR* In) : S(In) {}
	explicit FName(const FString& In) : S(*In) {}
	bool IsNone() const { return S.empty(); }
	FString ToString() const { return FString(S); }
	bool operator==(const FName& O) const { return S == O.S; }
	bool operator<(const FName& O) const { return S < O.S; }
	std::wstring S;
};

class FText
{
public:
	static FText FromString(const FString& In) { FText T; T.V = In; return T; }
	static FText GetEmpty() { return FText(); }
	FString ToString() const { return V; }
	bool IsEmpty() const { return V.IsEmpty(); }
	FString V;
};

template <typename T, typename A = void> class TArray
{
public:
	using V = std::vector<std::conditional_t<std::is_same_v<T, bool>, char, T>>;
	TArray() = default;
	TArray(std::initializer_list<T> L) : D(L) {}
	int32 Num() const { return static_cast<int32>(D.size()); }
	bool IsEmpty() const { return D.empty(); }
	bool IsValidIndex(int32 I) const { return I >= 0 && I < Num(); }
	T& operator[](int32 I) { check(IsValidIndex(I)); return reinterpret_cast<T&>(D[I]); }
	const T& operator[](int32 I) const { check(IsValidIndex(I)); return reinterpret_cast<const T&>(D[I]); }
	T& Last() { return (*this)[Num() - 1]; }
	const T& Last() const { return (*this)[Num() - 1]; }
	int32 Add(const T& X) { D.push_back(X); return Num() - 1; }
	int32 Add(T&& X) { D.push_back(std::move(X)); return Num() - 1; }
	int32 AddUnique(const T& X) { if (!Contains(X)) { Add(X); } return 0; }
	int32 AddDefaulted() { D.emplace_back(); return Num() - 1; }
	T& AddDefaulted_GetRef() { D.emplace_back(); return Last(); }
	template <typename... P> int32 Emplace(P&&... Ps) { D.emplace_back(std::forward<P>(Ps)...); return Num() - 1; }
	void Append(const TArray& O) { D.insert(D.end(), O.D.begin(), O.D.end()); }
	void Insert(const T& X, int32 I) { D.insert(D.begin() + I, X); }
	void Reset(int32 = 0) { D.clear(); }
	void Empty(int32 = 0) { D.clear(); }
	void Reserve(int32 N) { D.reserve(N); }
	void SetNum(int32 N) { D.resize(N); }
	void SetNumZeroed(int32 N) { D.resize(N); }
	void SetNumUninitialized(int32 N) { D.resize(N); }
	void RemoveAt(int32 I) { check(IsValidIndex(I)); D.erase(D.begin() + I); }
	void RemoveAtSwap(int32 I) { RemoveAt(I); }
	int32 Remove(const T& X) { return RemoveAll([&](const T& Y) { return Y == X; }); }
	int32 RemoveSwap(const T& X) { return Remove(X); }
	template <typename P> int32 RemoveAll(P Pred) { const int32 N = Num(); D.erase(std::remove_if(D.begin(), D.end(), Pred), D.end()); return N - Num(); }
	template <typename P> int32 RemoveAllSwap(P Pred) { return RemoveAll(Pred); }
	bool Contains(const T& X) const { return std::find(D.begin(), D.end(), X) != D.end(); }
	template <typename P> bool ContainsByPredicate(P Pred) const { return FindByPredicate(Pred) != nullptr; }
	template <typename P> const T* FindByPredicate(P Pred) const { for (const T& X : D) { if (Pred(X)) { return &X; } } return nullptr; }
	template <typename P> T* FindByPredicate(P Pred) { for (T& X : D) { if (Pred(X)) { return &X; } } return nullptr; }
	template <typename P> int32 IndexOfByPredicate(P Pred) const { for (int32 I = 0; I < Num(); ++I) { if (Pred((*this)[I])) { return I; } } return -1; }
	template <typename U> int32 IndexOfByKey(const U& X) const { return IndexOfByPredicate([&](const T& Y) { return Y == X; }); }
	template <typename P> void Sort(P Pred) { std::sort(D.begin(), D.end(), Pred); }
	void Swap(int32 A1, int32 B) { std::swap(D[A1], D[B]); }
	T* GetData() { return reinterpret_cast<T*>(D.data()); }
	const T* GetData() const { return reinterpret_cast<const T*>(D.data()); }
	auto begin() { return D.begin(); } auto end() { return D.end(); }
	auto begin() const { return D.begin(); } auto end() const { return D.end(); }
	V D;
};
constexpr int32 INDEX_NONE = -1;

template <typename K, typename Va> class TMap
{
public:
	TMap() = default;
	TMap(std::initializer_list<std::pair<const K, Va>> L) : D(L) {}
	Va& Add(const K& Key, const Va& Value) { D[Key] = Value; return D[Key]; }
	Va& FindOrAdd(const K& Key) { return D[Key]; }
	Va* Find(const K& Key) { auto I = D.find(Key); return I == D.end() ? nullptr : &I->second; }
	const Va* Find(const K& Key) const { auto I = D.find(Key); return I == D.end() ? nullptr : &I->second; }
	bool Contains(const K& Key) const { return D.count(Key) > 0; }
	void Empty() { D.clear(); }
	void Reset() { D.clear(); }
	int32 Num() const { return static_cast<int32>(D.size()); }
	std::map<K, Va> D;
};

template <typename Sig> class TFunction : public std::function<Sig> { public: using std::function<Sig>::function; };
template <typename Sig> using TFunctionRef = const std::function<Sig>&;

struct FMath
{
	template <typename T> static T Max(T A, T B) { return A > B ? A : B; }
	template <typename T> static T Min(T A, T B) { return A < B ? A : B; }
	static double Max(double A, float B) { return std::max<double>(A, B); }
	static double Max(float A, double B) { return std::max<double>(A, B); }
	static double Min(double A, float B) { return std::min<double>(A, B); }
	template <typename T> static T Clamp(T X, T A, T B) { return X < A ? A : X > B ? B : X; }
	static double Clamp(double X, float A, float B) { return Clamp<double>(X, A, B); }
	template <typename T> static T Abs(T X) { return X < 0 ? -X : X; }
	template <typename T> static T Square(T X) { return X * X; }
	template <typename T> static T Sign(T X) { return X > 0 ? T(1) : X < 0 ? T(-1) : T(0); }
	static float Pow(float A, float B) { return std::pow(A, B); }
	static float Exp(float A) { return std::exp(A); }
	static float Sqrt(float A) { return std::sqrt(A); }
	static float Sin(float A) { return std::sin(A); } static double Sin(double A) { return std::sin(A); }
	static float Cos(float A) { return std::cos(A); } static double Cos(double A) { return std::cos(A); }
	static float Fmod(float A, float B) { return std::fmod(A, B); }
	static float Atan2(float A, float B) { return std::atan2(A, B); } static double Atan2(double A, double B) { return std::atan2(A, B); }
	static float Acos(float A) { return std::acos(A); } static double Acos(double A) { return std::acos(A); }
	static float DegreesToRadians(float A) { return A * UE_PI / 180.f; } static double DegreesToRadians(double A) { return A * UE_PI / 180.0; }
	static float RadiansToDegrees(float A) { return A * 180.f / UE_PI; } static double RadiansToDegrees(double A) { return A * 180.0 / UE_PI; }
	static int32 FloorToInt(float A) { return static_cast<int32>(std::floor(A)); } static int64 FloorToInt(double A) { return static_cast<int64>(std::floor(A)); }
	static int32 CeilToInt(float A) { return static_cast<int32>(std::ceil(A)); }
	static int32 RoundToInt(float A) { return static_cast<int32>(std::floor(A + 0.5f)); }
	template <typename T, typename U> static T Lerp(const T& A, const T& B, U X) { return static_cast<T>(A + (B - A) * X); }
	static float FInterpTo(float C, float T, float Dt, float S) { return S <= 0.f ? T : C + (T - C) * Clamp(Dt * S, 0.f, 1.f); }
	static float FInterpConstantTo(float C, float T, float Dt, float S) { return C + Clamp(T - C, -Dt * S, Dt * S); }
	static struct FVector VInterpTo(const struct FVector& C, const struct FVector& T, float Dt, float S);
	static struct FRotator RInterpTo(const struct FRotator& C, const struct FRotator& T, float Dt, float S);
	static struct FVector VRandCone(const struct FVector& Dir, float HalfAngle);
	static struct FVector VRand();
	static float PointDistToSegment(const struct FVector& P, const struct FVector& A, const struct FVector& B);
	static float FRand() { return static_cast<float>(rand()) / static_cast<float>(RAND_MAX); }
	static float FRandRange(float A, float B) { return A + (B - A) * FRand(); }
	static int32 RandRange(int32 A, int32 B) { return A + rand() % (B - A + 1); }
	static int32 Rand() { return rand(); }
	static float UnwindDegrees(float A) { return std::remainder(A, 360.f); } static double UnwindDegrees(double A) { return std::remainder(A, 360.0); }
};

struct FVector
{
	double X = 0, Y = 0, Z = 0;
	FVector() = default;
	explicit FVector(double A) : X(A), Y(A), Z(A) {}
	FVector(double A, double B, double C) : X(A), Y(B), Z(C) {}
	static const FVector ZeroVector, OneVector, UpVector, ForwardVector;
	FVector operator+(const FVector& O) const { return { X + O.X, Y + O.Y, Z + O.Z }; }
	FVector operator-(const FVector& O) const { return { X - O.X, Y - O.Y, Z - O.Z }; }
	FVector operator-() const { return { -X, -Y, -Z }; }
	FVector operator*(double S) const { return { X * S, Y * S, Z * S }; }
	FVector operator*(const FVector& O) const { return { X * O.X, Y * O.Y, Z * O.Z }; }
	FVector operator/(double S) const { return *this * (1.0 / S); }
	friend FVector operator*(double S, const FVector& V) { return V * S; }
	FVector& operator+=(const FVector& O) { return *this = *this + O; }
	FVector& operator-=(const FVector& O) { return *this = *this - O; }
	FVector& operator*=(double S) { return *this = *this * S; }
	bool operator==(const FVector& O) const { return X == O.X && Y == O.Y && Z == O.Z; }
	double Size() const { return std::sqrt(SizeSquared()); }
	double Size2D() const { return std::sqrt(X * X + Y * Y); }
	double SizeSquared() const { return X * X + Y * Y + Z * Z; }
	bool IsNearlyZero(double T = 1e-4) const { return std::abs(X) < T && std::abs(Y) < T && std::abs(Z) < T; }
	bool IsZero() const { return IsNearlyZero(0); }
	bool ContainsNaN() const { return X != X || Y != Y || Z != Z; }
	FVector GetSafeNormal() const { const double S = Size(); return S > 1e-8 ? *this / S : FVector(); }
	FVector GetSafeNormal2D() const { return FVector(X, Y, 0).GetSafeNormal(); }
	struct FRotator Rotation() const;
	static double Dist(const FVector& A, const FVector& B) { return (A - B).Size(); }
	static double Distance(const FVector& A, const FVector& B) { return (A - B).Size(); }
	static double DistSquared(const FVector& A, const FVector& B) { return (A - B).SizeSquared(); }
	static double Dist2D(const FVector& A, const FVector& B) { return (A - B).Size2D(); }
	static double DotProduct(const FVector& A, const FVector& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	static FVector CrossProduct(const FVector& A, const FVector& B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
};
inline const FVector FVector::ZeroVector(0, 0, 0), FVector::OneVector(1, 1, 1), FVector::UpVector(0, 0, 1), FVector::ForwardVector(1, 0, 0);
inline FVector FMath::VInterpTo(const FVector& C, const FVector& T, float Dt, float S) { return C + (T - C) * Clamp(Dt * S, 0.f, 1.f); }
inline FVector FMath::VRandCone(const FVector& Dir, float) { return Dir; }
inline FVector FMath::VRand() { return FVector::UpVector; }
inline float FMath::PointDistToSegment(const FVector& P, const FVector& A, const FVector& B)
{
	const FVector D = B - A; const double T = D.SizeSquared() > 0 ? Clamp<double>(FVector::DotProduct(P - A, D) / D.SizeSquared(), 0, 1) : 0;
	return static_cast<float>(FVector::Dist(P, A + D * T));
}

struct FRotator
{
	double Pitch = 0, Yaw = 0, Roll = 0;
	FRotator() = default;
	FRotator(double P, double Y, double R) : Pitch(P), Yaw(Y), Roll(R) {}
	static const FRotator ZeroRotator;
	// Same axes as Unreal's FRotationMatrix.
	void Axes(FVector& F, FVector& R, FVector& U) const
	{
		const double SP = std::sin(Pitch * M_PI / 180), CP = std::cos(Pitch * M_PI / 180), SY = std::sin(Yaw * M_PI / 180), CY = std::cos(Yaw * M_PI / 180), SR = std::sin(Roll * M_PI / 180), CR = std::cos(Roll * M_PI / 180);
		F = FVector(CP * CY, CP * SY, SP);
		R = FVector(SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP);
		U = FVector(-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP);
	}
	FVector RotateVector(const FVector& V) const { FVector F, R, U; Axes(F, R, U); return F * V.X + R * V.Y + U * V.Z; }
	FVector UnrotateVector(const FVector& V) const { FVector F, R, U; Axes(F, R, U); return { FVector::DotProduct(V, F), FVector::DotProduct(V, R), FVector::DotProduct(V, U) }; }
	FVector Vector() const { return RotateVector(FVector::ForwardVector); }
	FRotator GetNormalized() const { return { std::remainder(Pitch, 360.0), std::remainder(Yaw, 360.0), std::remainder(Roll, 360.0) }; }
	FRotator operator+(const FRotator& O) const { return { Pitch + O.Pitch, Yaw + O.Yaw, Roll + O.Roll }; }
	FRotator operator-(const FRotator& O) const { return { Pitch - O.Pitch, Yaw - O.Yaw, Roll - O.Roll }; }
	FRotator operator*(double S) const { return { Pitch * S, Yaw * S, Roll * S }; }
	static double NormalizeAxis(double A) { return std::remainder(A, 360.0); }
};
inline const FRotator FRotator::ZeroRotator(0, 0, 0);
inline FRotator FVector::Rotation() const { return { std::atan2(Z, Size2D()) * 180 / M_PI, std::atan2(Y, X) * 180 / M_PI, 0 }; }
inline FRotator FMath::RInterpTo(const FRotator&, const FRotator& T, float, float) { return T; }

struct FQuat { static const FQuat Identity; FRotator Rotator() const { return {}; } };
inline const FQuat FQuat::Identity;
struct FRotationMatrix { FRotator R; explicit FRotationMatrix(const FRotator& In) : R(In) {} };
struct FVector2D { double X = 0, Y = 0; FVector2D() = default; FVector2D(double A, double B) : X(A), Y(B) {} double Size() const { return std::sqrt(X * X + Y * Y); } FVector2D operator*(double S) const { return { X * S, Y * S }; } FVector2D operator+(const FVector2D& O) const { return { X + O.X, Y + O.Y }; } FVector2D operator-(const FVector2D& O) const { return { X - O.X, Y - O.Y }; } };
struct FTransform { FTransform() = default; explicit FTransform(const FVector& T) : L(T) {} FTransform(const FRotator& R, const FVector& T, const FVector& S = FVector::OneVector) : L(T), Ro(R), Sc(S) {} FVector GetLocation() const { return L; } FVector L; FRotator Ro; FVector Sc; };
struct FColor { uint8 R = 0, G = 0, B = 0, A = 255; FColor() = default; FColor(uint8 r, uint8 g, uint8 b, uint8 a = 255) : R(r), G(g), B(b), A(a) {} static const FColor White; };
inline const FColor FColor::White(255, 255, 255);
struct FLinearColor
{
	float R = 0, G = 0, B = 0, A = 1;
	constexpr FLinearColor() = default;
	constexpr FLinearColor(float r, float g, float b, float a = 1.f) : R(r), G(g), B(b), A(a) {}
	static const FLinearColor White, Black, Transparent;
	FLinearColor operator*(float S) const { return { R * S, G * S, B * S, A * S }; }
	FLinearColor operator+(const FLinearColor& O) const { return { R + O.R, G + O.G, B + O.B, A + O.A }; }
	FLinearColor operator-(const FLinearColor& O) const { return { R - O.R, G - O.G, B - O.B, A - O.A }; }
	FLinearColor CopyWithNewOpacity(float N) const { return { R, G, B, N }; }
	FColor ToFColor(bool) const { return {}; }
	bool operator==(const FLinearColor& O) const { return R == O.R && G == O.G && B == O.B && A == O.A; }
};
inline const FLinearColor FLinearColor::White(1, 1, 1), FLinearColor::Black(0, 0, 0), FLinearColor::Transparent(0, 0, 0, 0);

struct FRandomStream
{
	mutable int32 Seed = 0;
	FRandomStream() = default;
	explicit FRandomStream(int32 In) : Seed(In) {}
	float FRand() const { Seed = static_cast<int32>(static_cast<uint32>(Seed) * 196314165U + 907633515U); uint32 B = 0x3F800000U | (static_cast<uint32>(Seed) >> 9); float F; memcpy(&F, &B, 4); return F - 1.f; }
	float GetFraction() const { return FRand(); }
	float FRandRange(float A, float B) const { return A + (B - A) * FRand(); }
	int32 RandHelper(int32 A) const { return A > 0 ? FMath::Min(static_cast<int32>(FRand() * A), A - 1) : 0; }
	int32 RandRange(int32 A, int32 B) const { return A + RandHelper(B - A + 1); }
};
