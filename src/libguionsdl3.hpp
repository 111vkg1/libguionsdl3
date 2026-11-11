#ifndef LIBGUIONSDL3
#define LIBGUIONSDL3

#include<SDL3/SDL.h>
#include<vector>
#include<map>
#include<set>
#include<string>
#include<random>
#include<memory>
#include<stdexcept>
#include<algorithm>

class IdAlreadyExistsException : public std::exception
{
	private:
		std::string message;

	public:
		explicit IdAlreadyExistsException(int id)
			: message("Id " + std::to_string(id) + " already exists!") {}

		const char* what() const noexcept override
		{
			return message.c_str();
		}
};

#ifdef USETEXT

#include<SDL3_ttf/SDL_ttf.h>
extern TTF_Font *Font;
std::map<std::string, SDL_Texture*> TextureCash;
SDL_Color TextColor = {0,0,0,255};

#endif

#include<libguionsdl3/GOS3/GOS_Color.hpp>
#include<libguionsdl3/GOS3/GOS_Element.hpp>
#include<libguionsdl3/GOS3/GOS_Box.hpp>
#include<libguionsdl3/GOS3/GOS_Button.hpp>
#include<libguionsdl3/GOS3/GOS_Meter.hpp>

#ifdef USETEXT

#include<SDL3_image/SDL_image.h>
#include<libguionsdl3/GOS3/GOS_Text.hpp>

#endif // USETEXT

#ifdef USETEXTURES
#include<libguionsdl3/GOS3/GOS_Textured.hpp>
#endif

#include<libguionsdl3/GOS3/GOS_Menu.hpp>


struct GOS_GUI
{
    bool Visible = 1;
    SDL_Rect RFace = {0,0,0,0};
    std::vector<std::unique_ptr<GOS_Element>> Childs;
	int RepeatTicks = 250;
	std::set<int> *FreeIdPool = new std::set<int>({0, 1, 2});

    GOS_GUI() = default;

    ~GOS_GUI() = default;
    void AddElement(GOS_Element* element)
    {
		FreeIdPool->insert(*(FreeIdPool->rbegin())+1);
		element->Id = *(FreeIdPool->begin());
		FreeIdPool->erase(FreeIdPool->begin());
		element->FreeIdPool = this->FreeIdPool;
        Childs.push_back(std::unique_ptr<GOS_Element>(element));
    }
	void AddElementWithId(GOS_Element* element, int newId = -1)
	{
		std::unique_ptr<GOS_Element> ptr(element);
		
		if(newId > -1) ptr->Id = newId;
		if(FreeIdPool->contains(newId)){
			Childs.push_back(std::move(ptr));
			FreeIdPool->insert(*(FreeIdPool->rbegin())+1);
			FreeIdPool->erase(newId);
		}
		else if(this->GetElementById(newId) == nullptr){
			Childs.push_back(std::move(ptr));
		}
		else{
			throw IdAlreadyExistsException(newId);
		}
		return;
	}
    void Draw(SDL_Renderer* _r)
    {
        if(!Visible)
            return;
        for(auto& child : Childs) {
            if(child && child->Visible) {
                child->Draw(_r);
            }
        }
    }
	// Getters
    GOS_Element* GetElementAt(int x, int y)
    {
        for(auto& child : Childs) {
            if(child && child->Visible && child->MouseOn(x, y)) {
                return child.get();
            }
        }
        return nullptr;
    }
    GOS_Element* GetElementByName(std::string Name)
    {
        for(auto& child : Childs) {
        	if(child && child->GetName() == Name) {
           		return child.get();
           	}
			if(child->Childs.size() <= 0) continue;
        	if(!child->StoresName(Name)) continue;
			return child->GetByName(Name);
		}
        return nullptr;
    }
    GOS_Element* GetElementById(int id)
    {
		if(FreeIdPool->contains(id)) return nullptr;
        for(auto& child : Childs) {
            if(child && child->Id == id) {
                return child.get();
            }
			if(child->Childs.size() <= 0) continue;
        	if(!child->StoresId(id)) continue;
			return child->GetById(id);
		}
        return nullptr;
    }
	GOS_Element* GetSelected()
    {
        for(auto it = Childs.rbegin(); it != Childs.rend(); ++it) {
            auto& child = *it;
            if(child) {
                if(child->Active){
                    return child.get();
                }
            }
        }
        return nullptr;
    }
	// Erasers
    void EraseElementByName(std::string name)
    {
    	for(auto child = Childs.begin(); child != Childs.end(); ++child) {
            if(*child && (*child)->GetName() == name) {
                FreeIdPool->insert((*child)->Id); 
				Childs.erase(child);
				return;
            }
			if((*child)->Childs.size() <= 0) continue;
        	if(!(*child)->StoresName(name)) continue;
			FreeIdPool->insert((*child)->Id);
			(*child)->EraseByName(name);
			return;
		}
	}
    void EraseElementById(int id)
    {
		if(FreeIdPool->contains(id)) return;
        for(auto child = Childs.begin(); child != Childs.end(); ++child) {
            if(*child && (*child)->Id == id) {
                Childs.erase(child);
				FreeIdPool->insert(id);
				return;
            }
			if((*child)->Childs.size() <= 0) continue;
        	if(!(*child)->StoresId(id)) continue;
			(*child)->EraseById(id);
			FreeIdPool->insert(id);
			return;
		}
	}
	// Update
    void Update(float x, float y, SDL_Event ev)
    {
        for(auto& child : Childs) {
            if(child) {
                child->Update(x, y, ev);
            }
        }
		#ifdef USETEXT
		if(ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_BACKSPACE) {
        	for(auto& child : Childs) {
            	if(child) {
                	auto* inputBox = dynamic_cast<GOS_TextInputBox*>(child.get());
                	if(inputBox && !inputBox->Text.empty()) {
                		int now = SDL_GetTicks();
       		     		if(now - inputBox->LastCharTick >= RepeatTicks) {
                			inputBox->Text.pop_back();
                			inputBox->LastCharTick = now;
            	    		inputBox->LastChar = '\b';
            			}			
					}
            	}
        	}
    	}
		if(ev.type == SDL_EVENT_TEXT_INPUT) {
			for(auto& child : Childs) {
				GOS_TextInputBox* inputBox = dynamic_cast<GOS_TextInputBox*>(child.get());
            	if(inputBox && inputBox->Active == true) {
            		int now = SDL_GetTicks();
            		if(inputBox->LastChar != ev.text.text[0]) {
                		inputBox->Text += ev.text.text;
                		inputBox->LastChar = ev.text.text[0];
                		inputBox->LastCharTick = now;
            		} 
            		else if(now - inputBox->LastCharTick >= RepeatTicks) {
                		inputBox->Text += ev.text.text;
                		inputBox->LastCharTick = now;
            		}			
        		}
			}
		}
		#endif
    }
};

#include<libguionsdl3/GOS3/GOS_Take.hpp>

#endif // LIBGUIONSDL3
