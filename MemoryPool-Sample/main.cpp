#include "MemoryPool.h"
#include "MemoryPoolB.h"
#include <string>
#include <iostream>
#include "GlobalTime.h"
#include <atomic>
#include <thread>
#include <functional>


MemoryPool memoryPool;
MemoryPoolB memoryPool_B;

const int TEST_COUNT = 1'000'000;


struct Animal
{
public:
	inline static std::atomic<int> _ctorCnt{ 0 };
	inline static std::atomic<int> _dtorCnt{ 0 };

	static int GetCtorCnt()
	{
		return _ctorCnt.load();
	}

	static int GetDtorCnt()
	{
		return _dtorCnt.load();
	}

	static void ClearStatistics()
	{
		_ctorCnt.exchange(0);
		_dtorCnt.exchange(0);
	}
public:

	Animal()
	{
		_ctorCnt++;
		//std::cout << "Animal 생성" << std::endl;
	}

	~Animal()
	{
		_dtorCnt++;
		//std::cout << "Animal 소멸" << std::endl;
		// 여기서는 Dealloc 하지 않는다
	}
	
private:
	int age{};
	int height{};
	std::string name{};
};

template <typename Func>
void Run(Func&& func)
{
	auto t = std::thread(func);
	t.join();
}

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

Animal* CreateAnimal_B()
{
	void* memory = memoryPool_B.Alloc(sizeof(Animal));
	return new (memory) Animal();
}

void DestroyAnimal_B(Animal* animal)
{
	if (!animal) return;
	animal->~Animal();
	memoryPool_B.Dealloc(animal);
}

void Test_InsertDelete_NoMemoryPool()
{
	auto now_no = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = new Animal();
		delete animal;
	}
	auto end_no = TimeUtil::GetCurrentTime();

	std::cout << "No MemoryPool 걸린 시간 : " << end_no - now_no << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< " Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";
	Animal::ClearStatistics();
}

void Test_InsertDelete_MemoryPool()
{
	auto now_pool = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = CreateAnimal();
		DestroyAnimal(animal);
	}
	auto end_pool = TimeUtil::GetCurrentTime();

	std::cout << "MemoryPool 걸린 시간 : " << end_pool - now_pool << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< " Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";
	Animal::ClearStatistics();
}

void Test_InsertDelete_MemoryPool_B()
{
	auto now_pool_B = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = CreateAnimal_B();
		DestroyAnimal_B(animal);
	}
	auto end_pool_B = TimeUtil::GetCurrentTime();

	std::cout << "MemoryPool_B 걸린 시간 : " << end_pool_B - now_pool_B << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< " Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";

	Animal::ClearStatistics();
}

void Test_Insert_MemoryPool_B()
{
	auto now_pool_B = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = CreateAnimal_B();
	}
	auto end_pool_B = TimeUtil::GetCurrentTime();

	std::cout << "MemoryPool_B 걸린 시간 : " << end_pool_B - now_pool_B << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< " Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";

	Animal::ClearStatistics();
}

void Test_Insert_MemoryPool()
{
	auto now_pool_B = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = CreateAnimal();
	}
	auto end_pool_B = TimeUtil::GetCurrentTime();

	std::cout << "MemoryPool_B 걸린 시간 : " << end_pool_B - now_pool_B << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< "Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";

	Animal::ClearStatistics();
}

void Test_Insert_NoMemoryPool()
{
	auto now_pool = TimeUtil::GetCurrentTime();
	for (int i = 0; i < TEST_COUNT; i++)
	{
		Animal* animal = new Animal();
	}
	auto end_pool = TimeUtil::GetCurrentTime();

	std::cout << "MemoryPool 걸린 시간 : " << end_pool - now_pool << std::endl;
	std::cout << "Ctor 호출: " << Animal::GetCtorCnt()
		<< " Dtor 호출: " << Animal::GetDtorCnt()
		<< "\n";
	Animal::ClearStatistics();
}

void Test_Multiple_Threads(std::function<void(void)>&& func, std::string name)
{
	auto now_pool = TimeUtil::GetCurrentTime();
	for (int i = 0; i < 3; ++i)
	{
		Run([&func]()
			{
				func();
			});

	}
	auto end_pool = TimeUtil::GetCurrentTime();
	std::cout << "-------------------------------------------------------" << std::endl;
	std::cout << name << " 총 걸린시간: " << end_pool - now_pool << std::endl;
	std::cout << "-------------------------------------------------------" << std::endl;
}


int main()
{

	Test_InsertDelete_NoMemoryPool();
	Test_InsertDelete_MemoryPool();

	Test_InsertDelete_MemoryPool_B();

	Test_Insert_NoMemoryPool();
	//Test_Insert_MemoryPool(); // Error
	Test_Insert_MemoryPool_B();

	
	std::cout << "--------------------멀티 스레드 테스트 1. Insert----------------" << std::endl;
	Test_Multiple_Threads(&Test_Insert_NoMemoryPool, "Insert NoMemoryPool");
	//Test_Multiple_Threads(&Test_Insert_MemoryPool); // Error
	Test_Multiple_Threads(&Test_Insert_MemoryPool_B, "Insert MemoryPool_B");

	std::cout << "--------------------멀티 스레드 테스트 2. InsertDelete----------------" << std::endl;
	Test_Multiple_Threads(&Test_InsertDelete_NoMemoryPool, "InsertDelete NoMemoryPool");
	//Test_Multiple_Threads(&Test_Insert_MemoryPool); // Error
	Test_Multiple_Threads(&Test_InsertDelete_MemoryPool_B, "InsertDelete MemoryPool_B");
	

}