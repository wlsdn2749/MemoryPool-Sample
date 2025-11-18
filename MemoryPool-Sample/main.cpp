#include "MemoryPool.h"
#include <string>
#include <iostream>
#include "GlobalTime.h"

MemoryPool memoryPool;

struct Animal
{
public:

	Animal()
	{
		//std::cout << "Animal 생성" << std::endl;
	}

	~Animal()
	{
		//std::cout << "Animal 소멸" << std::endl;
		// 여기서는 Dealloc 하지 않는다
	}
	
private:
	int age{};
	int height{};
	std::string name{};
};

Animal* CreateAnimal()
{
	void* memory = memoryPool.Alloc(sizeof(Animal));
	return new (memory) Animal();
}

void DestroyAnimal(Animal* animal)
{ 
	if (!animal) return;
	animal->~Animal();
	memoryPool.Dealloc(animal);
}

int main()
{
	
		auto now_no = TimeUtil::GetCurrentTime();
		for (int i = 0; i < 1000000; i++)
		{
			Animal* animal = new Animal();
			delete animal;
		}
		auto end_no = TimeUtil::GetCurrentTime();
	
		auto now_pool = TimeUtil::GetCurrentTime();
		for (int i = 0; i < 1000000; i++)
		{
			Animal* animal = CreateAnimal();
			DestroyAnimal(animal);
		}
		auto end_pool = TimeUtil::GetCurrentTime();


		std::cout << "No MemoryPool 걸린 시간 : " << end_no - now_no << std::endl;
		std::cout << "MemoryPool 걸린 시간 : " << end_pool - now_pool << std::endl;
	
}