#include <iostream>  
#include <iomanip>  
#include <sstream>  
#include <openssl/md5.h>  
  
std::string md5_string(const std::string& s) {  
    // 创建一个MD5_CTX上下文  
    MD5_CTX c;  
    // 初始化MD5上下文  
    MD5_Init(&c);  
    // 更新需要加密的数据  
    MD5_Update(&c, s.c_str(), s.length());  
    // 完成MD5计算，获取结果  
    unsigned char md[MD5_DIGEST_LENGTH];  
    MD5_Final(md, &c);  
  
    // 将结果转换为32位大写字符串  
    std::stringstream ss;  
    for(int i = 0; i < MD5_DIGEST_LENGTH; i++) {  
        ss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)md[i];  
    }  
    return ss.str();  
}  
  
int main() {  
	std::string input  = R"(bizContent=[{"cameraNum":"101","gantryId":"2005001","ipAddress":"192.168.1.56"}]&encryptType=NONE&signType=MD5&timestamp=2023-03-29T04:15:50&version=V1.00&filename=INIT_VIUINIT_REQ_2005001101_20230329041550167.json)";
	std::string input2 = R"(bizContent=[{"cameraNum":"101","gantryId":"2005001","ipAddress":"192.168.1.56"}]&encryptType=NONE&signType=MD5&timestamp=2023-03-29T04:58:30&version=V1.00&filname=INIT_VIUINIT_REQ_2005001101_20230329045830952.json)";
	if(input == input2){
		std::cout<<"same\n";
	}else{
		std::cout<<"diff\n";
	}
	std::string md5_hash = md5_string(input);
	std::cout << "MD5 Hash of \"" << input << "\": " << md5_hash << std::endl; 

	std::string md5_hash2 = md5_string(input2);
	std::cout << "MD5 Hash of \"" << input2 << "\": " << md5_hash2 << std::endl; 
    return 0;  
}