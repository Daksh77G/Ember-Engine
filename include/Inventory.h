#ifndef INVENTORY_H
#define INVENTORY_H
#include "Weapon.h"
#include <algorithm>
#include <set>
#include <string>
#include <vector>

enum class ItemCategory { WEAPON, CONSUMABLE, MATERIAL, KEY_ITEM };
struct ItemDefinition {
    const char* id;
    const char* name;
    const char* description;
    ItemCategory category;
    int maxStack;
    WeaponId weapon;
};
inline const ItemDefinition* FindItemDefinition(const std::string& id){
    static const ItemDefinition catalog[]={
        {"worn_iron_sword","WORN IRON SWORD",
         "A weathered iron blade with a leather grip. The weapon you carried into the Hollow.",
         ItemCategory::WEAPON,1,WeaponId::WORN_IRON_SWORD},
        {"vesper_greatsword","VESPER GREATSWORD","The cathedral guardian's greatsword. Heavy blows demand a deliberate opening.",ItemCategory::WEAPON,1,WeaponId::VESPER_GREATSWORD},
        {"iron_scrap","IRON SCRAP","Salvaged iron. A material for future repairs and crafting.",ItemCategory::MATERIAL,99,WeaponId::WORN_IRON_SWORD},
        {"faded_cloth","FADED CLOTH","Worn but usable cloth. A material for future crafting.",ItemCategory::MATERIAL,99,WeaponId::WORN_IRON_SWORD},
        {"old_watch_token","OLD WATCH TOKEN","An old gate token. Keep it; its purpose is not yet known.",ItemCategory::KEY_ITEM,1,WeaponId::WORN_IRON_SWORD}
    };
    for(const auto& item:catalog)if(id==item.id)return &item;
    return nullptr;
}
struct ItemStack {std::string id;int quantity;};
struct Inventory {
    static constexpr int CAPACITY=24;
    static constexpr int MAX_STACK=999;
    std::vector<ItemStack> items={{"worn_iron_sword",1}};
    std::string equippedWeapon="worn_iron_sword";
    static bool ValidId(const std::string& id){
        if(id.empty()||id.size()>48)return false;
        for(char c:id)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return false;
        return true;
    }
    int Quantity(const std::string& id)const{
        for(const auto& item:items)if(item.id==id)return item.quantity;
        return 0;
    }
    bool IsValid()const{
        if(items.size()>CAPACITY)return false;
        std::set<std::string> unique;
        for(const auto& item:items){
            const auto* definition=FindItemDefinition(item.id);
            const int limit=definition?definition->maxStack:MAX_STACK;
            if(!ValidId(item.id)||item.quantity<1||item.quantity>limit||!unique.insert(item.id).second)return false;
        }
        const auto* equipped=FindItemDefinition(equippedWeapon);
        return equipped&&equipped->category==ItemCategory::WEAPON&&Quantity(equippedWeapon)>0;
    }
    bool AddItem(const std::string& id,int quantity){
        const auto* definition=FindItemDefinition(id);
        if(!definition||quantity<=0)return false;
        for(auto& item:items)if(item.id==id){
            if(quantity>definition->maxStack-item.quantity)return false;
            item.quantity+=quantity;return true;
        }
        if(items.size()>=CAPACITY||quantity>definition->maxStack)return false;
        items.push_back({id,quantity});return true;
    }
    bool RemoveItem(const std::string& id,int quantity){
        if(quantity<=0||id==equippedWeapon)return false;
        for(auto it=items.begin();it!=items.end();++it)if(it->id==id){
            if(quantity>it->quantity)return false;
            it->quantity-=quantity;if(it->quantity==0)items.erase(it);return true;
        }
        return false;
    }
    bool EquipWeapon(const std::string& id){
        const auto* definition=FindItemDefinition(id);
        if(!definition||definition->category!=ItemCategory::WEAPON||Quantity(id)<1)return false;
        equippedWeapon=id;return true;
    }
    std::vector<const ItemStack*> Filtered(int filter)const{
        std::vector<const ItemStack*> result;
        for(const auto& item:items){
            const auto* definition=FindItemDefinition(item.id);
            if(filter==0||(definition&&static_cast<int>(definition->category)==filter-1))result.push_back(&item);
        }
        return result;
    }
};
#endif
