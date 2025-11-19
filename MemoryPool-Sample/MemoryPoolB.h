#pragma once
#include <vector>
#include <list>

#include <deque>
#include <mutex>

using byte = unsigned char;

struct MemoryHeader
{
	uint8_t bucketId;
};

const int POOL_SIZE = 1'000'000; // 1MB;
class MemoryPoolB
{

public:
	MemoryPoolB()
	{
		buckets.resize(4);
		MemoryReAlloc();
	}
	virtual ~MemoryPoolB()
	{

	}

public:
	void* Alloc(size_t size)
	{
		auto bucketId = GetBucket(size);
		if (bucketId == -1)
		{
			auto raw = reinterpret_cast<MemoryHeader*>(::operator new(sizeof(MemoryHeader) + size));
			raw->bucketId = -1; // 풀 미사용 표시 (예시)
			return raw + 1;
		}
		

		auto bucketSize = GetBucketSize(bucketId);
		auto memorySize = bucketSize + sizeof(MemoryHeader);

		

		if (POOL_SIZE < startIdx + memorySize) // POOL_SIZE보다 더 큰 영역을 할당하려고 한 경우
		{
			MemoryReAlloc();
		}

		MemoryHeader* ptr;
		std::lock_guard<std::mutex> lock(_lock);

		if (!buckets[bucketId].empty())
		{
			ptr = buckets[bucketId].front(); buckets[bucketId].pop_front();
		}
		
		else
		{
			byte* raw = memory + startIdx; // 시작 위치 주소
			startIdx += bucketSize + sizeof(MemoryHeader);

			auto* header = reinterpret_cast<MemoryHeader*>(raw);
			header->bucketId = bucketId;

			ptr = header;
		}
		return ptr + 1;
	}

	void Dealloc(void* data)
	{
		auto* header = reinterpret_cast<MemoryHeader*>(data) - 1;
		auto bucketId = header->bucketId;

		if (bucketId == -1)
		{
			::operator delete(header);
			return;
		}

		std::lock_guard<std::mutex> lock(_lock);
		buckets[bucketId].push_front(header);
	}

private:
	void MemoryReAlloc()
	{
		std::lock_guard<std::mutex> lock(_lock);
		startIdx = 0;
		memory = new byte[POOL_SIZE];
		memories.emplace_back(memory);
	}

	int GetBucket(size_t size)
	{
		if (size <= 8)   return 0;
		if (size <= 32)  return 1;
		if (size <= 128) return 2;
		if (size <= 512) return 3;
		return -1; // 풀에서 처리 안 함
	}

	int GetBucketSize(int bucketIdx)
	{
		if(bucketIdx == 0) return 8;
		if(bucketIdx == 1) return 32;
		if(bucketIdx == 2) return 128;
		if(bucketIdx == 3) return 512;
		return -1;
	}

private:
	int startIdx{};
	byte* memory;
	std::vector<byte*> memories;
	std::vector<std::list<MemoryHeader*>> buckets; // 8, 32, 128, 512
	std::mutex _lock;
	
};

