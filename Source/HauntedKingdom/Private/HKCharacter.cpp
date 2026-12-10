#include "HKCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "HKInteractable.h"
#include "HKInventoryComponent.h"
#include "HKHealthComponent.h"
#include "HKNoiseEmitterComponent.h"
#include "InputComponent.h"
#include "InputCoreTypes.h"
AHKCharacter::AHKCharacter(){PrimaryActorTick.bCanEverTick=false;GetCapsuleComponent()->InitCapsuleSize(42,96);bUseControllerRotationPitch=false;bUseControllerRotationYaw=false;bUseControllerRotationRoll=false;GetCharacterMovement()->bOrientRotationToMovement=true;GetCharacterMovement()->RotationRate=FRotator(0,540,0);GetCharacterMovement()->JumpZVelocity=520;GetCharacterMovement()->AirControl=0.30f;GetCharacterMovement()->MaxWalkSpeed=WalkSpeed;CameraBoom=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));CameraBoom->SetupAttachment(RootComponent);CameraBoom->TargetArmLength=340;CameraBoom->bUsePawnControlRotation=true;CameraBoom->SetRelativeLocation(FVector(0,0,65));FollowCamera=CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));FollowCamera->SetupAttachment(CameraBoom,USpringArmComponent::SocketName);FollowCamera->bUsePawnControlRotation=false;Inventory=CreateDefaultSubobject<UHKInventoryComponent>(TEXT("Inventory"));Health=CreateDefaultSubobject<UHKHealthComponent>(TEXT("Health"));CreateDefaultSubobject<UHKNoiseEmitterComponent>(TEXT("NoiseEmitter"));}
void AHKCharacter::BeginPlay(){Super::BeginPlay();GetCharacterMovement()->MaxWalkSpeed=WalkSpeed;}
void AHKCharacter::SetupPlayerInputComponent(UInputComponent* P){Super::SetupPlayerInputComponent(P);check(P);P->BindAxis(TEXT("MoveForward"),this,&AHKCharacter::MoveForward);P->BindAxis(TEXT("MoveRight"),this,&AHKCharacter::MoveRight);P->BindAxis(TEXT("Turn"),this,&APawn::AddControllerYawInput);P->BindAxis(TEXT("LookUp"),this,&APawn::AddControllerPitchInput);P->BindAction(TEXT("Jump"),IE_Pressed,this,&ACharacter::Jump);P->BindAction(TEXT("Jump"),IE_Released,this,&ACharacter::StopJumping);P->BindAction(TEXT("Sprint"),IE_Pressed,this,&AHKCharacter::StartSprint);P->BindAction(TEXT("Sprint"),IE_Released,this,&AHKCharacter::StopSprint);P->BindAction(TEXT("Interact"),IE_Pressed,this,&AHKCharacter::TryInteract);}
void AHKCharacter::MoveForward(float V){if(!Controller||FMath::IsNearlyZero(V))return;const FRotator R(0,Controller->GetControlRotation().Yaw,0);AddMovementInput(FRotationMatrix(R).GetUnitAxis(EAxis::X),V);}
void AHKCharacter::MoveRight(float V){if(!Controller||FMath::IsNearlyZero(V))return;const FRotator R(0,Controller->GetControlRotation().Yaw,0);AddMovementInput(FRotationMatrix(R).GetUnitAxis(EAxis::Y),V);}
void AHKCharacter::StartSprint(){GetCharacterMovement()->MaxWalkSpeed=SprintSpeed;}
void AHKCharacter::StopSprint(){GetCharacterMovement()->MaxWalkSpeed=WalkSpeed;}
void AHKCharacter::TryInteract(){if(!FollowCamera||!GetWorld())return;const FVector Start=FollowCamera->GetComponentLocation();const FVector End=Start+FollowCamera->GetForwardVector()*InteractionDistance;FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerInteraction),false,this);FHitResult Hit;const bool bHit=GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(InteractionRadius),Params);if(!bHit||!Hit.GetActor())return;AActor* A=Hit.GetActor();if(A->GetClass()->ImplementsInterface(UHKInteractable::StaticClass()))IHKInteractable::Execute_Interact(A,this);}