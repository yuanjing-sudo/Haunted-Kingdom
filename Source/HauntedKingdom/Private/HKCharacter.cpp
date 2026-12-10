#include "HKCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "HKInteractable.h"
#include "HKInventoryComponent.h"
#include "HKHealthComponent.h"
#include "HKNoiseEmitterComponent.h"
#include "HKPlayerStealthComponent.h"
#include "InputComponent.h"
#include "InputCoreTypes.h"

AHKCharacter::AHKCharacter()
{
    PrimaryActorTick.bCanEverTick = false;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    Movement->JumpZVelocity = 520.0f;
    Movement->AirControl = 0.30f;
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 340.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    Inventory = CreateDefaultSubobject<UHKInventoryComponent>(TEXT("Inventory"));
    Health = CreateDefaultSubobject<UHKHealthComponent>(TEXT("Health"));
    Stealth = CreateDefaultSubobject<UHKPlayerStealthComponent>(TEXT("Stealth"));
    CreateDefaultSubobject<UHKNoiseEmitterComponent>(TEXT("NoiseEmitter"));
}
void AHKCharacter::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}
void AHKCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    check(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AHKCharacter::MoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AHKCharacter::MoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &APawn::AddControllerYawInput);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &APawn::AddControllerPitchInput);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AHKCharacter::StartSprint);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AHKCharacter::StopSprint);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Pressed, this, &AHKCharacter::StartCrouch);
    PlayerInputComponent->BindAction(TEXT("Crouch"), IE_Released, this, &AHKCharacter::StopCrouch);
    PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AHKCharacter::TryInteract);
}
void AHKCharacter::MoveForward(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
}
void AHKCharacter::MoveRight(float Value)
{
    if (!Controller || FMath::IsNearlyZero(Value)) return;
    const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
}
void AHKCharacter::StartSprint()
{
    if (bIsCrouched) return;
    bSprintRequested = true;
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}
void AHKCharacter::StopSprint()
{
    bSprintRequested = false;
    GetCharacterMovement()->MaxWalkSpeed = bIsCrouched ? CrouchSpeed : WalkSpeed;
}
void AHKCharacter::StartCrouch()
{
    bSprintRequested = false;
    GetCharacterMovement()->MaxWalkSpeed = CrouchSpeed;
    Crouch();
}
void AHKCharacter::StopCrouch()
{
    UnCrouch();
    GetCharacterMovement()->MaxWalkSpeed = bSprintRequested ? SprintSpeed : WalkSpeed;
}
void AHKCharacter::TryInteract()
{
    if (!FollowCamera || !GetWorld()) return;
    const FVector Start = FollowCamera->GetComponentLocation();
    const FVector End = Start + FollowCamera->GetForwardVector() * InteractionDistance;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerInteraction), false, this);
    FHitResult Hit;
    const bool bHit = GetWorld()->SweepSingleByChannel(
        Hit, Start, End, FQuat::Identity, ECC_Visibility,
        FCollisionShape::MakeSphere(InteractionRadius), Params);
    if (!bHit || !Hit.GetActor()) return;
    AActor* Target = Hit.GetActor();
    if (Target->GetClass()->ImplementsInterface(UHKInteractable::StaticClass()))
        IHKInteractable::Execute_Interact(Target, this);
}