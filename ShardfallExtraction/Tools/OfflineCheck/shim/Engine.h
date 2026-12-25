// Stand-in declarations for the Unreal classes this project touches.
// Signatures follow Unreal's own, so a wrong argument or a misspelled call fails here too.
// Members that matter for shadowing (Owner, Controller, Mesh...) are here on purpose.
#pragma once
#include "Core.h"

#define SHARDFALL_API
#define WITH_EDITOR 1
#define UE_ARRAY_COUNT(A) static_cast<int32>(sizeof(A) / sizeof((A)[0]))
#define SF_BODY(Class, Base) public: using Super = Base; using ThisClass = Class; static class UClass* StaticClass(); private:
#define DECLARE_MULTICAST_DELEGATE_OneParam(Name, A) struct Name : TMulticast<A> {}
#define DECLARE_MULTICAST_DELEGATE_ThreeParams(Name, A, B, C) struct Name : TMulticast<A, B, C> {}
#define IMPLEMENT_PRIMARY_GAME_MODULE(Impl, Name, Title) Impl Name##Module
#define DOREPLIFETIME(Class, Member) do { (void)sizeof(&Class::Member); (void)OutLifetimeProps; } while (0)
#define DOREPLIFETIME_CONDITION(Class, Member, Condition) do { (void)sizeof(&Class::Member); (void)OutLifetimeProps; (void)(Condition); } while (0)
struct FDefaultGameModuleImpl {};
enum ELifetimeCondition { COND_None, COND_OwnerOnly };
struct FLifetimeProperty {};

// --- Smart pointers and delegates ---
template <typename T> class TSharedRef;
template <typename T> class TSharedPtr
{
public:
	TSharedPtr() = default; TSharedPtr(std::nullptr_t) {}
	template <typename U> requires std::is_convertible_v<U*, T*> TSharedPtr(const TSharedPtr<U>& O) : P(O.P) {}
	template <typename U> requires std::is_convertible_v<U*, T*> TSharedPtr(const TSharedRef<U>& O) : P(O.P) {}
	bool IsValid() const { return P != nullptr; } void Reset() { P.reset(); } T* Get() const { return P.get(); } T* operator->() const { return P.get(); }
	TSharedRef<T> ToSharedRef() const;
	std::shared_ptr<T> P;
};
template <typename T> class TSharedRef
{
public:
	explicit TSharedRef(std::shared_ptr<T> In) : P(In) {}
	template <typename U> requires std::is_convertible_v<U*, T*> TSharedRef(const TSharedRef<U>& O) : P(O.P) {}
	T* operator->() const { return P.get(); } T& operator*() const { return *P; } T& Get() const { return *P; }
	std::shared_ptr<T> P;
};
template <typename T> TSharedRef<T> TSharedPtr<T>::ToSharedRef() const { return TSharedRef<T>(P); }

template <typename... A> struct TMulticast
{
	template <typename C> void AddUObject(C* Object, void (C::*Method)(A...)) {}
	void Broadcast(A...) const {}
};

// --- Objects ---
class UObject; class UWorld; class AActor; class APawn; class APlayerController; class UPackage; class AController; class UPrimitiveComponent;
class UClass {};
template <typename T> class TSubclassOf { public: TSubclassOf() = default; TSubclassOf(UClass*) {} TSubclassOf(std::nullptr_t) {} TSubclassOf& operator=(UClass*) { return *this; } };
class UObject { public: virtual ~UObject() = default; UWorld* GetWorld() const; UPackage* GetOutermost() const; static UClass* StaticClass(); template <typename T> bool IsA() const { return true; } };
class UPackage : public UObject { public: int32 GetPIEInstanceID() const; };
class UInterface : public UObject {};
template <typename T> class TObjectPtr
{
public:
	TObjectPtr() = default; TObjectPtr(std::nullptr_t) {} TObjectPtr(T* In) : P(In) {}
	template <typename U> requires std::is_convertible_v<U*, T*> TObjectPtr(const TObjectPtr<U>& O) : P(O.P) {}
	operator T*() const { return P; } T* operator->() const { return P; } T& operator*() const { return *P; } T* Get() const { return P; }
	explicit operator bool() const { return P != nullptr; }
	T* P = nullptr;
};
template <typename T> class TWeakObjectPtr
{
public:
	TWeakObjectPtr() = default; TWeakObjectPtr(std::nullptr_t) {} TWeakObjectPtr(T* In) : P(In) {} TWeakObjectPtr(const TObjectPtr<T>& In) : P(In.P) {}
	bool IsValid() const { return P != nullptr; } T* Get() const { return P; } T* operator->() const { return P; } T& operator*() const { return *P; }
	bool operator==(const TWeakObjectPtr& O) const { return P == O.P; }
	T* P = nullptr;
};
template <typename T, typename F> T* Cast(F* In) { return dynamic_cast<T*>(In); }
template <typename T, typename F> const T* Cast(const F* In) { return dynamic_cast<const T*>(In); }
template <typename T, typename F> T* Cast(const TObjectPtr<F>& In) { return dynamic_cast<T*>(In.P); }
template <typename T, typename F> T* CastChecked(F* In) { return static_cast<T*>(In); }
template <typename T, typename F> T* CastChecked(const TObjectPtr<F>& In) { return static_cast<T*>(In.P); }
inline bool IsValid(const UObject* O) { return O != nullptr; }
template <typename T> T* NewObject(UObject* Outer, FName Name = NAME_None) { return nullptr; }
template <typename T> T* LoadObject(UObject* Outer, const TCHAR* Name) { return nullptr; }
template <typename T> const T* GetDefault() { return nullptr; }

struct FVector_NetQuantize : FVector { FVector_NetQuantize() = default; FVector_NetQuantize(const FVector& V) : FVector(V) {} };
struct FVector_NetQuantizeNormal : FVector { FVector_NetQuantizeNormal() = default; FVector_NetQuantizeNormal(const FVector& V) : FVector(V) {} };
struct FKey { const char* N = ""; bool operator==(const FKey& O) const { return N == O.N; } };
struct EKeys { static const FKey W, A, S, D, E, R, C, Q, G, X, H, V, T, F, P, One, Two, Tab, Escape, SpaceBar, LeftShift, LeftControl, LeftMouseButton, RightMouseButton, MouseScrollUp, MouseScrollDown; };
namespace EEndPlayReason { enum Type { Destroyed, Quit }; }

// --- Collision ---
enum ECollisionChannel { ECC_WorldStatic, ECC_WorldDynamic, ECC_Pawn, ECC_Visibility, ECC_Camera };
enum ECollisionResponse { ECR_Ignore, ECR_Overlap, ECR_Block };
namespace ECollisionEnabled { enum Type { NoCollision, QueryOnly }; }
enum class ESpawnActorCollisionHandlingMethod : uint8 { Undefined, AlwaysSpawn };
struct FCollisionObjectQueryParams { FCollisionObjectQueryParams(ECollisionChannel) {} };
struct FCollisionQueryParams { FCollisionQueryParams(FName Tag, bool bComplex, const AActor* Ignore = nullptr) {} };
struct FCollisionShape { static FCollisionShape MakeSphere(float) { return {}; } };
struct FHitResult { FVector ImpactPoint, ImpactNormal, Location; AActor* GetActor() const; UPrimitiveComponent* GetComponent() const; };

// --- Components ---
enum ELevelTick { LEVELTICK_All };
struct FActorComponentTickFunction {};
struct FTickFunction { bool bCanEverTick = false; };
class UActorComponent : public UObject
{
public:
	FTickFunction PrimaryComponentTick;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const {}
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) {}
	virtual void BeginPlay() {}
	void RegisterComponent(); void SetNetAddressable(); AActor* GetOwner() const; void DestroyComponent();
protected:
	void SetIsReplicatedByDefault(bool);
private:
	AActor* OwnerPrivate = nullptr;
};
namespace EComponentMobility { enum Type { Static, Movable }; }
class USceneComponent : public UActorComponent
{
public:
	void SetupAttachment(USceneComponent*, FName Socket = NAME_None); void SetRelativeLocation(FVector); void SetRelativeRotation(FRotator); void SetRelativeScale3D(FVector);
	void SetRelativeLocationAndRotation(FVector, FRotator); void SetWorldRotation(FRotator); void AddLocalRotation(FRotator); FVector GetRelativeLocation() const;
	void SetVisibility(bool, bool bPropagate = false); void SetMobility(EComponentMobility::Type);
};
struct FComponentHitSignature { template <typename C> void AddDynamic(C*, void (C::*)(UPrimitiveComponent*, AActor*, UPrimitiveComponent*, FVector, const FHitResult&)) {} };
class UMaterialInterface : public UObject {};
class UPrimitiveComponent : public USceneComponent
{
public:
	FComponentHitSignature OnComponentHit;
	void SetCollisionProfileName(FName, bool = true); void SetCollisionEnabled(ECollisionEnabled::Type); void SetCollisionObjectType(ECollisionChannel); void SetCollisionResponseToAllChannels(ECollisionResponse);
	void SetCollisionResponseToChannel(ECollisionChannel, ECollisionResponse); void SetMaterial(int32, UMaterialInterface*); void SetCastShadow(bool); void SetCanEverAffectNavigation(bool); void IgnoreActorWhenMoving(AActor*, bool);
};
class UStaticMesh : public UObject {};
class UStaticMeshComponent : public UPrimitiveComponent { public: bool SetStaticMesh(UStaticMesh*); };
class UCapsuleComponent : public UPrimitiveComponent { public: void InitCapsuleSize(float, float); void SetCapsuleSize(float, float, bool = true); };
class USphereComponent : public UPrimitiveComponent { public: void InitSphereRadius(float); };
class ULightComponent : public USceneComponent { public: void SetIntensity(float); void SetLightColor(FLinearColor, bool = true); void SetCastShadows(bool); };
class UPointLightComponent : public ULightComponent { public: void SetAttenuationRadius(float); };
class USpotLightComponent : public UPointLightComponent { public: void SetOuterConeAngle(float); };
class UDirectionalLightComponent : public ULightComponent { public: void SetAtmosphereSunLight(bool); };
class USkyLightComponent : public USceneComponent { public: bool bRealTimeCapture = false; };
class USkyAtmosphereComponent : public USceneComponent {};
class UExponentialHeightFogComponent : public USceneComponent { public: void SetFogDensity(float); };
class USpringArmComponent : public USceneComponent { public: FVector SocketOffset; float TargetArmLength = 0; bool bUsePawnControlRotation = false; };
class UCameraComponent : public USceneComponent { public: float FieldOfView = 90; void SetFieldOfView(float); };
class UMovementComponent : public UActorComponent { public: FVector Velocity; TObjectPtr<USceneComponent> UpdatedComponent; };
class UProjectileMovementComponent : public UMovementComponent { public: float InitialSpeed, MaxSpeed, ProjectileGravityScale, Bounciness, Friction; bool bInitialVelocityInLocalSpace, bRotationFollowsVelocity, bShouldBounce; };
enum EMovementMode : int { MOVE_None, MOVE_Walking, MOVE_Flying };
struct FNavAgentProperties { bool bCanCrouch = false; };
class UCharacterMovementComponent : public UMovementComponent
{
public:
	float MaxWalkSpeed, MaxWalkSpeedCrouched, MaxFlySpeed, JumpZVelocity, AirControl, BrakingDecelerationWalking, BrakingDecelerationFlying, MaxStepHeight;  bool bOrientRotationToMovement; FRotator RotationRate; EMovementMode DefaultLandMovementMode;
	bool IsFalling() const; bool IsCrouching() const; void SetCrouchedHalfHeight(const float); FNavAgentProperties& GetNavAgentPropertiesRef(); void SetMovementMode(EMovementMode, uint8 = 0);
};
class UMaterialInstanceDynamic : public UMaterialInterface { public: static UMaterialInstanceDynamic* Create(UMaterialInterface*, UObject*); void SetVectorParameterValue(FName, FLinearColor); };

// --- Sound ---
struct FSoundAttenuationSettings { FVector AttenuationShapeExtents; float FalloffDistance; };
class USoundAttenuation : public UObject { public: FSoundAttenuationSettings Attenuation; };
class USoundBase : public UObject { public: float Duration; };
class USoundWave : public USoundBase { public: int32 NumChannels; uint8 bLooping : 1; void SetSampleRate(uint32); };
class USoundWaveProcedural : public USoundWave { public: void QueueAudio(const uint8*, const int32); };
class UAudioComponent : public USceneComponent { public: void Stop(); };

// --- Timers ---
struct FTimerHandle {};
struct FTimerDelegate { template <typename F> static FTimerDelegate CreateWeakLambda(UObject*, F) { return {}; } };
class FTimerManager { public: void SetTimer(FTimerHandle&, const FTimerDelegate&, float, bool); template <typename C> void SetTimer(FTimerHandle&, C*, void (C::*)(), float, bool) {} };

// --- Actors ---
enum ENetMode { NM_Standalone, NM_DedicatedServer, NM_ListenServer, NM_Client };
enum ENetRole { ROLE_None, ROLE_Authority };
class AActor : public UObject
{
public:
	FTickFunction PrimaryActorTick; bool bReplicates = false, bAlwaysRelevant = false;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>&) const {}
	virtual void Tick(float DeltaSeconds) {}
	virtual void BeginPlay() {}
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) {}
	template <typename T> T* CreateDefaultSubobject(FName) { return nullptr; }
	FVector GetActorLocation() const; FRotator GetActorRotation() const; FVector GetActorForwardVector() const; FVector GetVelocity() const; bool SetActorLocationAndRotation(FVector, FRotator); bool SetActorRotation(FRotator);
	float GetSimpleCollisionRadius() const; float GetSimpleCollisionHalfHeight() const; bool HasAuthority() const; bool Destroy(); void SetLifeSpan(float); void FinishSpawning(const FTransform&);
	void SetNetUpdateFrequency(float); void SetReplicateMovement(bool); APawn* GetInstigator() const; FTimerManager& GetWorldTimerManager() const; ENetMode GetNetMode() const; AActor* GetOwner() const;
protected:
	TObjectPtr<USceneComponent> RootComponent; TObjectPtr<class UInputComponent> InputComponent;
	TObjectPtr<AActor> Owner; TObjectPtr<APawn> Instigator; TArray<FName> Tags; TArray<TObjectPtr<AActor>> Children; TArray<FName> Layers; int Role = 0, RemoteRole = 0; float InitialLifeSpan = 0, CustomTimeDilation = 1;
};
class APlayerState : public AActor { public: FString GetPlayerName() const; private: float Score = 0, Ping = 0; };
class AController : public AActor
{
public:
	FRotator GetControlRotation() const; virtual void SetControlRotation(const FRotator&); virtual void GetPlayerViewPoint(FVector&, FRotator&) const; virtual void UnPossess(); void Possess(APawn*); APawn* GetPawn() const; bool IsLocalController() const;
	TObjectPtr<APlayerState> PlayerState;
private:
	TObjectPtr<APawn> Pawn; TObjectPtr<class ACharacter> Character; TObjectPtr<USceneComponent> TransformComponent;
protected:
	FRotator ControlRotation; FName StateName;
};
class AAIController : public AController { public: static UClass* StaticClass(); };
enum class EAutoPossessAI : uint8 { Disabled, PlacedInWorldOrSpawned };
class APawn : public AActor
{
public:
	bool bUseControllerRotationYaw = false; TSubclassOf<AController> AIControllerClass; EAutoPossessAI AutoPossessAI; TObjectPtr<AController> Controller; float BaseEyeHeight = 0;
	void AddMovementInput(FVector, float = 1.f, bool = false); FVector GetLastMovementInputVector() const; virtual FRotator GetBaseAimRotation() const; AController* GetController() const; APlayerState* GetPlayerState() const; bool IsLocallyControlled() const;
private:
	TObjectPtr<APlayerState> PlayerState;
};
class ACharacter : public APawn
{
public:
	UCapsuleComponent* GetCapsuleComponent() const; UCharacterMovementComponent* GetCharacterMovement() const;
	void Jump(); void Crouch(bool = false); void UnCrouch(bool = false); void LaunchCharacter(FVector, bool, bool);
private:
	TObjectPtr<USceneComponent> Mesh; TObjectPtr<UCharacterMovementComponent> CharacterMovement; TObjectPtr<UCapsuleComponent> CapsuleComponent;
};
class AGameStateBase : public AActor { public: virtual double GetServerWorldTimeSeconds() const; TArray<TObjectPtr<APlayerState>> PlayerArray; };
class AGameModeBase : public AActor
{
public:
	TSubclassOf<APawn> DefaultPawnClass; TSubclassOf<APlayerController> PlayerControllerClass; TSubclassOf<AGameStateBase> GameStateClass; TSubclassOf<class AHUD> HUDClass; TObjectPtr<AGameStateBase> GameState;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController*) {}
	template <typename T> T* GetGameState() const { return nullptr; }
};
template <typename T> class TActorIterator { public: explicit TActorIterator(const UWorld*) {} explicit operator bool() const { return false; } void operator++() {} T* operator*() const { return nullptr; } };

class USaveGame : public UObject {};
class UDeveloperSettings : public UObject {};
class UWorldSubsystem : public UObject {};

class UGameViewportClient : public UObject { public: void AddViewportWidgetContent(TSharedRef<class SWidget>, const int32 = 0); void RemoveViewportWidgetContent(TSharedRef<class SWidget>); };
class UWorld : public UObject
{
public:
	double GetTimeSeconds() const; ENetMode GetNetMode() const; FTimerManager& GetTimerManager() const; UGameViewportClient* GetGameViewport() const;
	template <typename T> T* GetSubsystem() const { return nullptr; }
	template <typename T> T* GetGameState() const { return nullptr; }
	template <typename T> T* GetAuthGameMode() const { return nullptr; }
	template <typename T> T* SpawnActor(const FVector&, const FRotator&) { return nullptr; }
	template <typename T> T* SpawnActorDeferred(UClass*, const FTransform&, AActor* = nullptr, APawn* = nullptr, ESpawnActorCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::Undefined) { return nullptr; }
	bool LineTraceSingleByChannel(FHitResult&, const FVector&, const FVector&, ECollisionChannel, const FCollisionQueryParams&) const; bool LineTraceSingleByObjectType(FHitResult&, const FVector&, const FVector&, const FCollisionObjectQueryParams&) const;
	bool LineTraceTestByObjectType(const FVector&, const FVector&, const FCollisionObjectQueryParams&) const; bool SweepSingleByObjectType(FHitResult&, const FVector&, const FVector&, const FQuat&, const FCollisionObjectQueryParams&, const FCollisionShape&) const;
	bool OverlapAnyTestByObjectType(const FVector&, const FQuat&, const FCollisionObjectQueryParams&, const FCollisionShape&) const;
};

// --- Player ---
class ULocalPlayer : public UObject { public: template <typename T> T* GetSubsystem() const { return nullptr; } };
struct FInputModeDataBase {}; struct FInputModeGameOnly : FInputModeDataBase {}; struct FInputModeUIOnly : FInputModeDataBase { FInputModeUIOnly& SetWidgetToFocus(TSharedPtr<class SWidget>); };
enum ETravelType { TRAVEL_Absolute };
class APlayerController : public AController
{
public:
	bool bShowMouseCursor = false; virtual void PlayerTick(float) {} void SetInputMode(const FInputModeDataBase&); void GetInputMouseDelta(float&, float&) const; ULocalPlayer* GetLocalPlayer() const;
	void ClientSetRotation(FRotator, bool = false); void ClientTravel(const FString&, ETravelType, bool = false);
	TObjectPtr<class UPlayer> Player; TObjectPtr<class AHUD> MyHUD; TObjectPtr<class UPlayerInput> PlayerInput; TObjectPtr<UObject> PlayerCameraManager, CheatManager;
protected:
	virtual void SetupInputComponent() {}
};
class UFont : public UObject {};
class UEngine : public UObject { public: UFont* GetLargeFont(); }; extern UEngine* GEngine;
class UCanvas : public UObject { public: float ClipX, ClipY; };
class AHUD : public AActor
{
public:
	virtual void DrawHUD() {} APlayerController* GetOwningPlayerController() const; void DrawRect(FLinearColor, float, float, float, float); void DrawLine(float, float, float, float, FLinearColor, float = 0.f); FVector Project(FVector, bool = true) const;
	void DrawText(const FString&, FLinearColor, float, float, UFont* = nullptr, float = 1.f, bool = false); void GetTextSize(const FString&, float&, float&, UFont* = nullptr, float = 1.f) const;
	TObjectPtr<APlayerController> PlayerOwner;
protected:
	TObjectPtr<UCanvas> Canvas, DebugCanvas;
};

// --- Enhanced Input ---
class UInputModifier : public UObject {}; class UInputModifierNegate : public UInputModifier {};
enum class EInputActionValueType : uint8 { Boolean, Axis1D };
class UInputAction : public UObject { public: EInputActionValueType ValueType; };
struct FInputActionValue { template <typename T> T Get() const { return T(); } };
struct FInputActionInstance { const UInputAction* GetSourceAction() const; };
struct FEnhancedActionKeyMapping { TArray<TObjectPtr<UInputModifier>> Modifiers; };
class UInputMappingContext : public UObject { public: FEnhancedActionKeyMapping& MapKey(const UInputAction*, FKey); };
enum class ETriggerEvent : uint8 { None, Triggered, Started, Completed };
class UInputComponent : public UActorComponent {};
class UEnhancedInputComponent : public UInputComponent
{
public:
	template <typename C> void BindAction(const UInputAction*, ETriggerEvent, C*, void (C::*)(const FInputActionValue&)) {}
	template <typename C> void BindAction(const UInputAction*, ETriggerEvent, C*, void (C::*)(const FInputActionInstance&)) {}
};
class UEnhancedInputLocalPlayerSubsystem : public UObject { public: void AddMappingContext(const UInputMappingContext*, int32); };

namespace EQuitPreference { enum Type { Quit }; }
struct UKismetSystemLibrary { static void QuitGame(const UObject*, APlayerController*, EQuitPreference::Type, bool); };
struct UGameplayStatics
{
	static UAudioComponent* SpawnSoundAtLocation(const UObject*, USoundBase*, FVector, FRotator = FRotator::ZeroRotator, float = 1.f, float = 1.f, float = 0.f, USoundAttenuation* = nullptr);
	static UAudioComponent* SpawnSound2D(const UObject*, USoundBase*, float = 1.f, float = 1.f);
	static USaveGame* LoadGameFromSlot(const FString&, const int32); static USaveGame* CreateSaveGameObject(TSubclassOf<USaveGame>); static bool SaveGameToSlot(USaveGame*, const FString&, const int32);
	static void OpenLevel(const UObject*, FName, bool = true, FString = FString());
};

// --- Slate ---
struct FMargin { FMargin(float) {} FMargin(float, float) {} FMargin(float, float, float, float) {} };
struct FSlateBrush {}; struct FSlateColorBrush : FSlateBrush { FSlateColorBrush(const FLinearColor&) {} }; struct FSlateColor { FSlateColor(const FLinearColor&) {} }; struct FSlateFontInfo {};
struct FButtonStyle { FButtonStyle& SetNormal(const FSlateBrush&); FButtonStyle& SetHovered(const FSlateBrush&); FButtonStyle& SetPressed(const FSlateBrush&); FButtonStyle& SetDisabled(const FSlateBrush&); FButtonStyle& SetNormalPadding(const FMargin&); FButtonStyle& SetPressedPadding(const FMargin&); };
struct ISlateStyle { const FSlateBrush* GetBrush(const char*) const; }; struct FCoreStyle { static const ISlateStyle& Get(); static FSlateFontInfo GetDefaultFontStyle(const char*, int32); };
struct FGeometry {}; struct FKeyEvent { FKey GetKey() const; }; struct FReply { static FReply Handled(); static FReply Unhandled(); };
enum EHorizontalAlignment { HAlign_Fill, HAlign_Left, HAlign_Center, HAlign_Right }; enum EVerticalAlignment { VAlign_Fill, VAlign_Center };
class SWidget { public: virtual ~SWidget() = default; virtual bool SupportsKeyboardFocus() const { return false; } virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent&); virtual void Tick(const FGeometry&, const double, const float) {} private: FName Tag; bool bCanTick = false; };
struct FContentSlot { FContentSlot& operator[](const TSharedRef<SWidget>&) { return *this; } };
class SCompoundWidget : public SWidget { protected: FContentSlot ChildSlot; };
#define SF_ARG(Class, Type, Name) FArguments& Name(Type) { return *this; }
#define SF_WIDGET(Class, Base) class Class : public Base { public: struct FArguments { FArguments& operator[](const TSharedRef<SWidget>&) { return *this; } FArguments& operator+(const struct FSlot&) { return *this; }
#define SF_WIDGET_END };
SF_WIDGET(STextBlock, SWidget) SF_ARG(0, FText, Text) SF_ARG(0, FSlateFontInfo, Font) SF_ARG(0, FSlateColor, ColorAndOpacity) SF_ARG(0, bool, AutoWrapText) }; void Construct(const FArguments&) {} };
SF_WIDGET(SBox, SWidget) SF_ARG(0, FMargin, Padding) SF_ARG(0, float, WidthOverride) SF_ARG(0, float, HeightOverride) }; void Construct(const FArguments&) {} };
SF_WIDGET(SBorder, SCompoundWidget) SF_ARG(0, const FSlateBrush*, BorderImage) SF_ARG(0, FSlateColor, BorderBackgroundColor) SF_ARG(0, FMargin, Padding) SF_ARG(0, EHorizontalAlignment, HAlign) SF_ARG(0, EVerticalAlignment, VAlign) }; void Construct(const FArguments&) {} };
SF_WIDGET(SButton, SBorder) SF_ARG(0, const FButtonStyle*, ButtonStyle) SF_ARG(0, bool, IsFocusable) SF_ARG(0, bool, IsEnabled) SF_ARG(0, EHorizontalAlignment, HAlign) SF_ARG(0, EVerticalAlignment, VAlign) template <typename F> requires std::is_invocable_r_v<FReply, F> FArguments& OnClicked_Lambda(F) { return *this; } }; void Construct(const FArguments&) {} };
SF_WIDGET(SEditableTextBox, SBorder) SF_ARG(0, FText, Text) SF_ARG(0, FText, HintText) template <typename F> requires std::is_invocable_v<F, const FText&> FArguments& OnTextChanged_Lambda(F) { return *this; } }; void Construct(const FArguments&) {} };
#define SF_BOX(Class, Extra) class Class : public SWidget { public: \
	struct FSlotArgs { Extra FSlotArgs& HAlign(EHorizontalAlignment) { return *this; } FSlotArgs& VAlign(EVerticalAlignment) { return *this; } FSlotArgs& Padding(FMargin) { return *this; } FSlotArgs& operator[](const TSharedRef<SWidget>&) { return *this; } }; \
	static FSlotArgs Slot() { return {}; } FSlotArgs AddSlot() { return {}; } struct FArguments { FArguments& operator+(const FSlotArgs&) { return *this; } }; void Construct(const FArguments&) {} };
SF_BOX(SVerticalBox, FSlotArgs& AutoHeight() { return *this; } FSlotArgs& FillHeight(float) { return *this; })
SF_BOX(SHorizontalBox, FSlotArgs& AutoWidth() { return *this; } FSlotArgs& FillWidth(float) { return *this; })
SF_BOX(SScrollBox, )
template <typename W> struct TDecl { TSharedRef<W> operator<<=(const typename W::FArguments& Args) const { auto New = std::make_shared<W>(); New->Construct(Args); return TSharedRef<W>(New); } };
#define SNew(Type) TDecl<Type>() <<= typename Type::FArguments()
#define SAssignNew(Var, Type) Var = TDecl<Type>() <<= typename Type::FArguments()
#define SLATE_BEGIN_ARGS(Type) public: struct FArguments { using WidgetArgsType = FArguments; FArguments()
#define SLATE_ARGUMENT(Type, Name) Type _##Name; FArguments& Name(Type In##Name) { _##Name = In##Name; return *this; }
#define SLATE_END_ARGS() };
