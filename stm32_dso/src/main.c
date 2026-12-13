#include "stm32f4xx.h"

int main(void) {
    //enable GPIOA clock (set bit 0 for A, 1;2;3 as a B;C;D) 
    RCC->AHB1ENR |= (1 << 0);

    //set PA6 as an output pin (page 158)
    GPIOA -> MODER |= (1 << 12);

    while(1) {
	//set PA6 high.... shift 1 to bit 6
        GPIOA->ODR |= (1 << 6);

	//delay for
        for (volatile int i = 0; i < 100000; i++);

	//clear bit 6.. set pa6 0~  
        GPIOA->ODR &= ~(1 << 6);

        for (volatile int i = 0; i < 100000; i++);
    }
}
