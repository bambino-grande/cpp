#include "number.h"
#include <cstring>

uint64_t GetShift(const uint239_t& value) {
    uint64_t res = 0;
    for (int i = 0; i < 35; i++) {
        uint64_t tmp = (value.data[i] >> 7); 
        res |= tmp;
        if (i < 34) {
            res = (res << 1);
        }
    }
    return res;
}

void circularShiftLeftWithoutShift(uint239_t& number, int bitShift) {
    bitShift = bitShift % 245;
    if (bitShift < 0)
        bitShift+=245;
    int byteShift = bitShift / 7;
    int bitShit = bitShift % 7;    
    uint64_t value = GetShift(number);
    uint8_t carry = 0;
    uint8_t current;
    uint239_t tmp;
    for (int i = 0; i < 35; i++) {
        tmp.data[i] = 0b00000000;
    }
    if (byteShift > 0) {
        for (int i = 0; i < 35; i++) {
            tmp.data[i] |= (number.data[(i + byteShift) % 35]) & 0b01111111;
        }
        for(int i = 34; i>=0; i--){
            number.data[i] = tmp.data[i];
        }
    }
    for(int i = 34; i>=0; i--){
        tmp.data[i] = 0;
    }

    for(int i = 34; i>=0; i--)
    {
        carry = ((number.data[i] & 0b01111111) >> (7 - bitShit));
        current = (number.data[(i - 1 + 35)%35] & 0b01111111) << (bitShit);
        tmp.data[(i - 1 + 35)%35] = carry | current;
    }
    
    for(int i = 34; i>=0; i--)
    {
        number.data[i] = tmp.data[i];
    }

    for(int i = 34; i>= 0; i--){
        number.data[i] = number.data[i] & 0b01111111;  
        number.data[i] |= ((value & 1) << 7);
        value = value >> 1;
    }
}

int compare(const uint239_t& lhs, const uint239_t& rhs) {
    uint239_t lhs_aligned = lhs;
    uint239_t rhs_aligned = rhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);

    circularShiftLeftWithoutShift(lhs_aligned, 245 - shftLhs);
    circularShiftLeftWithoutShift(rhs_aligned, 245 - shftRhs);

    for (int i = 0; i < 35; ++i) {
        uint8_t a = lhs_aligned.data[i] & 0x7F;
        uint8_t b = rhs_aligned.data[i] & 0x7F;
        if (a > b) return 1;
        if (a < b) return -1;
    }
    return 0;
}

uint239_t FromInt(uint32_t value, uint32_t shift) {
    uint239_t number;

    for (int i = 0; i < 35; i++)
        number.data[i] = 0;
    
    for(int j = 34; j > 29; j--){
        number.data[j] = value % 128;
        value = value / 128;
    }
    uint32_t global_shift = shift;
    uint8_t tmpp;
    for(int j = 34; j >= 0; j--){
        tmpp = shift % 2;
        number.data[j] |= (tmpp << 7);
        shift = shift >> 1;
    } 
    circularShiftLeftWithoutShift(number, static_cast<int>(global_shift));    
    return number;
}

uint239_t FromString(const char* str, uint32_t shift) {
    uint239_t number;
    for (int i = 0; i < 35; ++i)
        number.data[i] = 0;

    uint64_t val = 0;
    for (const char* p = str; *p; ++p) {
        val = val * 10 + (*p - '0');
    }

    int bitIndex = 244;
    while (val > 0 && bitIndex >= 0) {
        int byteIndex = bitIndex / 7;
        int bitPos = 6 - (bitIndex % 7);
        uint8_t bit = val & 1;
        number.data[byteIndex] |= (bit << bitPos);
        val >>= 1;
        --bitIndex;
    }
    uint64_t shiftValue = shift;
    for (int i = 34; i >= 0; --i) {
        uint8_t shiftBit = (shiftValue >> (34 - i)) & 1;
        number.data[i] = (number.data[i] & 0x7F) | (shiftBit << 7);
    }
    circularShiftLeftWithoutShift(number, shift % 245);
    return number;
}

bool operator==(const uint239_t& lhs, const uint239_t& rhs) {
    uint239_t lhs_tmp = lhs;
    uint239_t rhs_tmp = rhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);

    circularShiftLeftWithoutShift(lhs_tmp, 245 - shftLhs);
    circularShiftLeftWithoutShift(rhs_tmp, 245 - shftRhs);

    for (int i = 0; i < 35; ++i) {
        if ((lhs_tmp.data[i] & 0x7F) != (rhs_tmp.data[i] & 0x7F))
            return false;
    }
    return true;
}

bool operator!=(const uint239_t& lhs, const uint239_t& rhs) {
    return !(lhs == rhs);
}
void Bit_out(const uint239_t val) {
    for (int i = 0; i < 35; ++i) {
        std::cout << i << ' ';
        for (int j = 128; j > 0; j >>= 1) {
            std::cout << ((val.data[i] & j) ? 1 : 0);
        }
        std::cout << std::endl;
    }
}

uint239_t operator+(const uint239_t& lhs, const uint239_t& rhs) {
    uint239_t lhs_tmp = lhs;
    uint239_t rhs_tmp = rhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);
    uint64_t bits = shftRhs + shftLhs;
    
    circularShiftLeftWithoutShift(lhs_tmp, 245 - shftLhs);
    circularShiftLeftWithoutShift(rhs_tmp, 245 - shftRhs);

    for (int i = 0; i < 35; ++i){
        lhs_tmp.data[i] = lhs_tmp.data[i]& 0x7F;
        rhs_tmp.data[i] = rhs_tmp.data[i]& 0x7F;
    }

    uint8_t carry = 0;
    uint239_t result = {0};
    for (int i = 34; i >= 0; --i) {
        uint8_t a = lhs_tmp.data[i] & 0x7F;
        uint8_t b = rhs_tmp.data[i] & 0x7F;
        uint16_t sum = a + b + carry;
        result.data[i] = sum & 0x7F;
        carry = sum>>7;
    }
    circularShiftLeftWithoutShift(result, bits);
    for(int i = 34; i >= 0 ; --i){
        if(bits % 2 == 1)
            result.data[i] += 128;
        bits = bits / 2;
    }

    return result;
}

uint239_t operator-(const uint239_t& lhs, const uint239_t& rhs) {
    uint239_t lhs_tmp = lhs;
    uint239_t rhs_tmp = rhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);
    uint64_t bits = shftRhs - shftLhs;
    circularShiftLeftWithoutShift(lhs_tmp, 245 - shftLhs);
    circularShiftLeftWithoutShift(rhs_tmp, 245 - shftRhs);

    uint8_t carry = 0;
    uint239_t result = {0};
    for (int i = 34; i > 0; --i) {
        uint8_t a = lhs_tmp.data[i] & 0x7F;
        uint8_t b = rhs_tmp.data[i] & 0x7F;
        uint16_t sum = a - b - carry;
        result.data[i] = sum & 0x7F;
        carry = (sum >> 7) & 1;
    }
    
    circularShiftLeftWithoutShift(result, bits);
    for(int i = 34; i >= 0 ; --i){
        if(bits % 2 == 1)
            result.data[i] += 128;
        bits = bits / 2;
    }
    return result;
}


uint239_t operator*(const uint239_t& lhs, const uint239_t& rhs) {
    uint239_t lhs_tmp = lhs;
    uint239_t rhs_tmp = rhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);
    uint64_t bits = shftRhs + shftLhs;
    
    if(rhs == FromInt(0,0) || lhs == FromInt(0,0))
        return FromInt(0,0);
    
    circularShiftLeftWithoutShift(rhs_tmp, 245 - shftRhs);
    circularShiftLeftWithoutShift(lhs_tmp, 245 - shftLhs);

    uint239_t res = {0};
    uint8_t carry = 0;
    int cnt = 0;
    uint239_t plucer;
    for (int i = 0; i < 35; ++i){
        lhs_tmp.data[i] = lhs_tmp.data[i]& 0x7F;
        rhs_tmp.data[i] = rhs_tmp.data[i]& 0x7F;
    }
    for(int j = 0; j < 239; j++){
        if ((rhs_tmp.data[34] & 0b00000001) == 0){
            circularShiftLeftWithoutShift(rhs_tmp, 244);
            cnt += 1;
            continue;
        }
        for(int i = 0; i < 35; i++)
            plucer.data[i] = lhs_tmp.data[i];
        circularShiftLeftWithoutShift(plucer, cnt);
        circularShiftLeftWithoutShift(rhs_tmp, 244);
        res = res + plucer;
        cnt += 1;
    }
    
    circularShiftLeftWithoutShift(res, bits);
    for(int i = 34; i >= 0 ; --i){
        if(bits % 2 == 1)
            res.data[i] += 128;
        bits = bits / 2;
    }
    return res;
}

int flag = 0, flag1 = 0;
uint239_t operator/(const uint239_t& lhs, const uint239_t& rhs) {
    if (compare(lhs, rhs) < 0) {
        return FromInt(0, 0);
    }
    uint239_t rightLhs = lhs;
    uint239_t rightRhs = rhs;
    uint239_t quotient;
    uint239_t remainder = lhs;

    uint64_t shftLhs = GetShift(lhs);
    uint64_t shftRhs = GetShift(rhs);
    uint64_t bits = shftLhs - shftRhs;
    circularShiftLeftWithoutShift(remainder, 245 - shftLhs);
    uint239_t divisor = rhs;
    circularShiftLeftWithoutShift(divisor, 245 - shftRhs);

    int shift_diff = 0;
    
    for (int i = 0; i < 35; ++i){
        remainder.data[i] = remainder.data[i]& 0x7F;
        divisor.data[i] = divisor.data[i]& 0x7F;
    }

    while (compare(divisor, remainder) <= 0 && shift_diff < 245) {
        circularShiftLeftWithoutShift(divisor, 1);
        divisor.data[34] = divisor.data[34] & 0b11111110;
        shift_diff++;
    }
    if (shift_diff > 0) {
        circularShiftLeftWithoutShift(divisor, 244);
        divisor.data[0] = divisor.data[0] & 0b10111111;
       shift_diff--;
    }
    
    for (int i = 0; i <= 244 - shift_diff; ++i) {
        if (remainder == FromInt(0,0))
            break;
        if (compare(divisor, remainder) <= 0) {
            remainder = remainder - divisor;

            int bitPos = 244 - (shift_diff - i);
            int byteIndex = bitPos / 7;
            int bitIndex = 6 - (bitPos % 7);
            quotient.data[byteIndex] |= (1 << bitIndex);
        }

        circularShiftLeftWithoutShift(divisor, 244);
        divisor.data[0] = divisor.data[0] & 0b10111111;
    }
    circularShiftLeftWithoutShift(quotient, bits);
    for(int i = 34; i >= 0 ; --i){
        if(bits % 2 == 1)
            quotient.data[i] += 128;
        bits = bits / 2;
    }
    return quotient;
}


std::ostream& operator<<(std::ostream& stream, const uint239_t& value) {
    uint239_t zero = {0};
    if (value == zero) {
        stream << '0';
        return stream;
    }

    uint239_t val = value;
    uint239_t ten = FromInt(10, 0);
    uint8_t digits[100];
    int index = 0;
    while (compare(val, zero) > 0) { 
        uint239_t remainder = (val - ((val/ten)*ten));
        circularShiftLeftWithoutShift(remainder, 245 - GetShift(remainder));
        digits[index++] = remainder.data[34] & 0b01111111;
        val = val / ten;
    }

    for (int i = index - 1; i >= 0; --i) {
        stream << (char)(digits[i] + '0');
    }
    
    return stream;
}