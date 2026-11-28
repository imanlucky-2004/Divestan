#include "DivestanItemDatabase.h"

void UDivestanItemDatabase::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Definitions.Reset();

	auto Add = [this](EDivestanItem Item, const FText& Name, const FText& Desc, int32 Stack, bool bConsume, const FLinearColor& Color)
	{
		FDivestanItemDef Def;
		Def.Item = Item;
		Def.DisplayName = Name;
		Def.Description = Desc;
		Def.MaxStack = Stack;
		Def.bConsumable = bConsume;
		Def.Color = Color;
		Definitions.Add(Def);
	};

	Add(EDivestanItem::Battery,
		NSLOCTEXT("DivestanItems", "Battery", "باتری چراغ‌قوه"),
		NSLOCTEXT("DivestanItems", "BatteryDesc", "باتری نیمه‌کاره. برای شارژ چراغ‌قوه استفاده کن."),
		4, true, FLinearColor(0.95f, 0.78f, 0.25f));

	Add(EDivestanItem::Medicine,
		NSLOCTEXT("DivestanItems", "Medicine", "شربت درمان"),
		NSLOCTEXT("DivestanItems", "MedicineDesc", "داروی گیاهی روستاییان. کمی از سلامتت را بازمی‌گرداند."),
		3, true, FLinearColor(0.65f, 0.15f, 0.15f));

	Add(EDivestanItem::Lockpick,
		NSLOCTEXT("DivestanItems", "Lockpick", "ابزار قفل"),
		NSLOCTEXT("DivestanItems", "LockpickDesc", "یک تیغهٔ باریک فلزی. قفل‌های ساده را باز می‌کند."),
		2, false, FLinearColor(0.72f, 0.72f, 0.78f));

	Add(EDivestanItem::KeyVillage,
		NSLOCTEXT("DivestanItems", "KeyVillage", "کلید خانهٔ بزرگ"),
		NSLOCTEXT("DivestanItems", "KeyVillageDesc", "کلیدی زنگ‌زده با نقش خورشید. به خانهٔ بزرگ تعلق دارد."),
		1, false, FLinearColor(0.86f, 0.66f, 0.28f));

	Add(EDivestanItem::KeyCrypt,
		NSLOCTEXT("DivestanItems", "KeyCrypt", "کلید دخمه"),
		NSLOCTEXT("DivestanItems", "KeyCryptDesc", "کلیدی سیاه و سنگین. دسته‌اش شبیه بال پرنده است."),
		1, false, FLinearColor(0.45f, 0.42f, 0.55f));

	Add(EDivestanItem::Stone,
		NSLOCTEXT("DivestanItems", "Stone", "سنگ پرتابی"),
		NSLOCTEXT("DivestanItems", "StoneDesc", "سنگ کوچکی از بستر رودخانه. صدایش موجود را گمراه می‌کند."),
		5, true, FLinearColor(0.40f, 0.40f, 0.42f));

	Add(EDivestanItem::OilFlask,
		NSLOCTEXT("DivestanItems", "OilFlask", "کوزهٔ روغن"),
		NSLOCTEXT("DivestanItems", "OilFlaskDesc", "روغن سوختهٔ آتشدان. بوی دود و نفت می‌دهد."),
		3, false, FLinearColor(0.55f, 0.35f, 0.12f));

	Add(EDivestanItem::Note,
		NSLOCTEXT("DivestanItems", "Note", "یادداشت"),
		NSLOCTEXT("DivestanItems", "NoteDesc", "کاغذی تاشده. نوشته‌اش را نمی‌توانی در تاریکی بخوانی."),
		10, false, FLinearColor(0.85f, 0.80f, 0.65f));
}

FDivestanItemDef UDivestanItemDatabase::GetDefinition(EDivestanItem Item) const
{
	for (const FDivestanItemDef& Def : Definitions)
	{
		if (Def.Item == Item)
		{
			return Def;
		}
	}
	return FDivestanItemDef();
}

FText UDivestanItemDatabase::GetDisplayName(EDivestanItem Item) const
{
	return GetDefinition(Item).DisplayName;
}

FLinearColor UDivestanItemDatabase::GetColor(EDivestanItem Item) const
{
	return GetDefinition(Item).Color;
}
