#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32_multi_array.hpp"

//Struct used later for grouping together which array (/input/array#) we're working with, the current index we're tracking within that array, and the number we're currently at in the array
struct int32_arr {
    //The number we're currently at in the array
    int32_t num;
    //Which (/input/array#) this is
    size_t arrayNum;
    //The index of 'num' in the array
    size_t numIndex;

    int32_arr(int32_t num, size_t arrayNum, size_t numIndex) {
        this->num = num;
        this->arrayNum = arrayNum;
        this->numIndex = numIndex;
    }
};

//A binary insertion method of 'newArr' into the sorted array 'currentSmallests'
size_t insertArr(std::vector<int32_arr> &currentSmallests, int32_arr newArr) {
    size_t left = 0;
    size_t right = currentSmallests.size();
    size_t middle = (left + right) / 2;

    while(left != right && middle != currentSmallests.size()) {
        if(currentSmallests[middle].num < newArr.num) {
            left = middle + 1;
        } else {
            right = middle;
        }

        middle = (left + right) / 2;
    }

    currentSmallests.insert(currentSmallests.begin() + middle, newArr);
    return middle;
}

int main(int argc, char ** argv) {
    rclcpp::init(argc, argv);
    
    rclcpp::Node::SharedPtr arrayMergerNode = rclcpp::Node::make_shared("arrayMergerNode");
    
    //The number of (/input/array#) we are merging
    const size_t numOfArrays = 2;
    //Keeps an updated list of all messages from the (/input/array#)
    std::vector<int32_t> arrayMsgs[numOfArrays];
    //The merged array
    std_msgs::msg::Int32MultiArray mergedMsg;
    //Prevents subscribers from going out of scope (as they are instantiated in a for-loop)
    std::shared_ptr<rclcpp::Subscription<std_msgs::msg::Int32MultiArray_<std::allocator<void>>, std::allocator<void>, std_msgs::msg::Int32MultiArray_<std::allocator<void>>, std_msgs::msg::Int32MultiArray_<std::allocator<void>>, rclcpp::message_memory_strategy::MessageMemoryStrategy<std_msgs::msg::Int32MultiArray_<std::allocator<void>>, std::allocator<void>>>> arraySubscribers[numOfArrays];

    auto outputPublisher = arrayMergerNode->create_publisher<std_msgs::msg::Int32MultiArray>("/output/array", 10);
    //Lambda function that parses a message from a given (/input/array#) and recomputes and publishes a merged array
    auto outputPublisherCallback = [numOfArrays, &arrayMsgs, &mergedMsg, &outputPublisher](size_t arrayNum, std_msgs::msg::Int32MultiArray::SharedPtr msg) {
        //Updates the message associated with the current (/input/array#)
        arrayMsgs[arrayNum] = std::vector<int32_t>(msg->data);

        std::vector<int32_t> mergedArray;
        //Keeps track of the current smallest element each array has not yet had merged, in a sorted list
        std::vector<int32_arr> currentSmallests;

        //Iterates through every (/input/array#) and inserts its first (smallest) element into currentSmallests
        for(size_t i = 0; i < numOfArrays; ++i) {
            if(arrayMsgs[i].size() > 0) {
                insertArr(currentSmallests, int32_arr(arrayMsgs[i][0], i, 0));
            }
        }

        //Goes until all elements have been added to the merged array
        while(currentSmallests.size() > 0) {
            int32_arr temp = currentSmallests[0];
            mergedArray.push_back(temp.num);
            //Erases the number we grabbed from from the currentSmallests list
            currentSmallests.erase(currentSmallests.begin());
            ++temp.numIndex;

            //If we're not at the end of the array whose number we erased, then add it's next number back into the currentSmallests list
            if(temp.numIndex < arrayMsgs[temp.arrayNum].size()) {
                temp.num = arrayMsgs[temp.arrayNum][temp.numIndex];
                insertArr(currentSmallests, temp);
            }
        }

        mergedMsg.data = mergedArray;
        outputPublisher->publish(mergedMsg);
    };

    //Creates a subscriber for (/input/array1), (/input/array2)... (input/array'numOfArrays')
    for(size_t i = 0; i < numOfArrays; ++i) {
        arraySubscribers[i] = arrayMergerNode->create_subscription<std_msgs::msg::Int32MultiArray>("/input/array" + std::to_string(i + 1), 10, [i, &outputPublisherCallback](std_msgs::msg::Int32MultiArray::SharedPtr msg) {
                outputPublisherCallback(i, msg);
        });
    }

    rclcpp::spin(arrayMergerNode);
    rclcpp::shutdown();
    return 0;
}
