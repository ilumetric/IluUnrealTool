#include "IluMaterialToolset.h"
#include "IluUnrealToolCore.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpressionComment.h"
#include "Materials/MaterialExpressionNamedReroute.h"
#include "Materials/MaterialFunction.h"

namespace IluMaterialReroute
{
	template <typename ExpressionsViewType>
	static UMaterialExpressionNamedRerouteDeclaration* FindDeclaration(const ExpressionsViewType& Expressions, FName Name)
	{
		for (UMaterialExpression* Expression : Expressions)
		{
			UMaterialExpressionNamedRerouteDeclaration* Declaration = Cast<UMaterialExpressionNamedRerouteDeclaration>(Expression);
			if (Declaration && Declaration->Name == Name)
			{
				return Declaration;
			}
		}
		return nullptr;
	}
}

FString UIluMaterialToolset::LinkNamedRerouteUsage(UMaterialExpression* Usage, FName DeclarationName)
{
	UMaterialExpressionNamedRerouteUsage* RerouteUsage = Cast<UMaterialExpressionNamedRerouteUsage>(Usage);
	if (!RerouteUsage)
	{
		return TEXT("Error: Usage is not a Named Reroute Usage expression.");
	}

	// Нода живёт внутри материала или функции материала — ищем объявление там же.
	UMaterialExpressionNamedRerouteDeclaration* Declaration = nullptr;
	UObject* Owner = RerouteUsage->GetOuter();
	if (UMaterial* Material = Cast<UMaterial>(Owner))
	{
		Declaration = IluMaterialReroute::FindDeclaration(Material->GetExpressions(), DeclarationName);
	}
	else if (UMaterialFunction* Function = Cast<UMaterialFunction>(Owner))
	{
		Declaration = IluMaterialReroute::FindDeclaration(Function->GetExpressions(), DeclarationName);
	}
	else
	{
		return TEXT("Error: Usage is not inside a Material or MaterialFunction.");
	}

	if (!Declaration)
	{
		UE_LOG(LogIluUnrealTool, Warning, TEXT("%s: нет объявления Named Reroute «%s»."), *GetNameSafe(Owner), *DeclarationName.ToString());
		return FString::Printf(TEXT("Error: no Named Reroute Declaration named '%s' in %s."), *DeclarationName.ToString(), *GetNameSafe(Owner));
	}

	RerouteUsage->Modify();
	RerouteUsage->Declaration = Declaration;
	RerouteUsage->DeclarationGuid = Declaration->VariableGuid;
	Owner->MarkPackageDirty();
	return TEXT("OK");
}

FString UIluMaterialToolset::SetCommentBounds(UMaterialExpression* Comment, int32 X, int32 Y, int32 SizeX, int32 SizeY)
{
	UMaterialExpressionComment* CommentBox = Cast<UMaterialExpressionComment>(Comment);
	if (!CommentBox)
	{
		return TEXT("Error: expression is not a Comment.");
	}

	CommentBox->Modify();
	CommentBox->MaterialExpressionEditorX = X;
	CommentBox->MaterialExpressionEditorY = Y;
	CommentBox->SizeX = FMath::Max(SizeX, 64);
	CommentBox->SizeY = FMath::Max(SizeY, 64);
	CommentBox->MarkPackageDirty();
	return TEXT("OK");
}
