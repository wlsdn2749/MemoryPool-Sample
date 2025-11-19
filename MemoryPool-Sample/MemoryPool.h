#pragma once
#include <cstddef>
#include <queue>
#include <mutex>

struct BlockHeader
{
	uint8_t bucketIdx;
	uint32_t blockIndex; // qIdx
};
class MemoryPool
{
public:
	MemoryPool()
	{
		memory = new unsigned char[1000000];
		memoryInfos = { {8, 10000}, {32, 2500}, {128, 625}, {512,125} };
		q = new std::queue<int>[4]; // 0:8, 1:32, 2:128, 3:512

		size_t offset = 0;
		bucketOffset.resize(4);

		for (int bucket = 0; bucket < 4; ++bucket)
		{
			const auto& memoryInfo = memoryInfos[bucket];
			int memorySize = memoryInfo.first;
			int memoryMaxCnt = memoryInfo.second;

			size_t stride = memorySize + sizeof(BlockHeader);

			bucketOffset[bucket] = offset; // 처음엔 0

			for (int i = 0; i < memoryMaxCnt; ++i)
			{
				q[bucket].push(i); // 사용가능한 idx
			}

			offset += stride * memoryMaxCnt; // memory와 BlockHeader를 포함 ex) 0: 1+8, 1: 1+32
		}

	}

	~MemoryPool()
	{

	}


public:
	void* Alloc(size_t size)
	{
		std::lock_guard<std::mutex> lock(_lock);
		auto bucketIdx = GetBucket(size); // 버킷 Idx
		auto blockIdx = q[bucketIdx].front(); q[bucketIdx].pop(); // 버킷에서 몇번째 위치인지?

		const auto& memoryInfo = memoryInfos[bucketIdx]; 
		int memorySize = memoryInfo.first;
		int memoryMaxCnt = memoryInfo.second;

		size_t stride = memorySize + sizeof(BlockHeader); // 실제 차지하는 메모리 
		unsigned char* ptr = memory + bucketOffset[bucketIdx] + stride * blockIdx; // 메모리 0에서 버킷 시작 위치로 옮긴 후, 실제 차지하는 메모리 만큼 이동

		auto* header = reinterpret_cast<BlockHeader*>(ptr);
		header->bucketIdx = static_cast<uint8_t>(bucketIdx);
		header->blockIndex = static_cast<uint32_t>(blockIdx);

		void* returnPtr = header + 1; // 헤더 뒤를 유저에게 반환
		return returnPtr;
	}

	void Dealloc(void* data)
	{
		auto* header = reinterpret_cast<BlockHeader*>(data) - 1; // 한칸 앞의 헤더 읽음

		int bucketIdx = header->bucketIdx;
		int blockIdx = header->blockIndex;

		std::lock_guard<std::mutex> lock(_lock);
		q[bucketIdx].push(blockIdx);
	}
private:
	int GetBucket(size_t size)
	{
		if (size <= 8)   return 0;
		if (size <= 32)  return 1;
		if (size <= 128) return 2;
		if (size <= 512) return 3;
		return -1; // 풀에서 처리 안 함
	}
private:
	unsigned char* memory;
	std::vector<std::pair<int, int>> memoryInfos;
	std::queue<int>* q;
	std::vector<size_t> bucketOffset; // 각 Bucket의 시작 주소

	std::mutex _lock;
	// 메모리 할때마다 증가
	// 
};

